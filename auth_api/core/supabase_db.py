import os
import re
import sqlite3
import httpx
from typing import Any, List, Optional, Tuple


class SupabaseRow:
    """Dict- and index-accessible row compatible with sqlite3.Row."""

    def __init__(self, data: dict):
        self._data = data
        self._keys = list(data.keys())
        self._values = list(data.values())

    def __getitem__(self, key):
        if isinstance(key, int):
            return self._values[key]
        return self._data[key]

    def get(self, key, default=None):
        return self._data.get(key, default)

    def keys(self):
        return self._keys

    def __iter__(self):
        return iter(self._keys)

    def __len__(self):
        return len(self._data)

    def __contains__(self, key):
        return key in self._data


def _split_top_level(text: str, sep: str) -> List[str]:
    parts: List[str] = []
    buf: List[str] = []
    depth = 0
    in_quote = False
    quote_char = ""
    i = 0
    sep_upper = sep.upper()
    sep_len = len(sep)
    while i < len(text):
        ch = text[i]
        if in_quote:
            buf.append(ch)
            if ch == quote_char:
                in_quote = False
            i += 1
            continue
        if ch in ("'", '"'):
            in_quote = True
            quote_char = ch
            buf.append(ch)
            i += 1
            continue
        if ch == "(":
            depth += 1
            buf.append(ch)
            i += 1
            continue
        if ch == ")":
            depth = max(0, depth - 1)
            buf.append(ch)
            i += 1
            continue
        if depth == 0 and text[i : i + sep_len].upper() == sep_upper:
            prev_ok = i == 0 or not text[i - 1].isalnum()
            next_ok = (i + sep_len >= len(text)) or not text[i + sep_len].isalnum()
            if sep in (",", "=") or (prev_ok and next_ok):
                parts.append("".join(buf).strip())
                buf = []
                i += sep_len
                continue
        buf.append(ch)
        i += 1
    tail = "".join(buf).strip()
    if tail:
        parts.append(tail)
    return parts


def _parse_literal(token: str, params: List[Any], param_idx: List[int]) -> Any:
    token = token.strip()
    if token == "?":
        val = params[param_idx[0]]
        param_idx[0] += 1
        return val
    if token.upper() == "NULL":
        return None
    if len(token) >= 2 and token[0] == "'" and token[-1] == "'":
        return token[1:-1].replace("''", "'")
    try:
        if "." in token:
            return float(token)
        return int(token)
    except ValueError:
        return token


def _format_pg_val(val: Any) -> str:
    if val is None:
        return "null"
    if isinstance(val, bool):
        return "true" if val else "false"
    return str(val)


def _strip_alias(col: str) -> str:
    col = col.strip()
    if "." in col and not col.startswith("'"):
        col = col.split(".", 1)[1]
    return col.strip()


def _parse_where(where_sql: str, params: List[Any], param_idx: List[int]) -> List[Tuple[str, str]]:
    """Convert SQL WHERE clause into PostgREST query parameters."""
    where_sql = where_sql.strip()
    if not where_sql:
        return []

    or_parts = _split_top_level(where_sql, "OR")
    if len(or_parts) > 1:
        or_exprs = []
        for part in or_parts:
            part_clean = part.strip()
            if part_clean.startswith("(") and part_clean.endswith(")"):
                part_clean = part_clean[1:-1].strip()
            sub = _parse_where(part_clean, params, param_idx)
            if len(sub) == 1:
                k, v = sub[0]
                or_exprs.append(f"{k}.{v}")
            else:
                and_items = ",".join(f"{k}.{v}" for k, v in sub)
                or_exprs.append(f"and({and_items})")
        return [("or", f"({','.join(or_exprs)})")]

    and_parts = _split_top_level(where_sql, "AND")
    filters: List[Tuple[str, str]] = []
    for part in and_parts:
        p = part.strip()
        if p.startswith("(") and p.endswith(")"):
            inner = p[1:-1].strip()
            filters.extend(_parse_where(inner, params, param_idx))
            continue

        m_null = re.match(r"^([A-Za-z0-9_.]+)\s+IS\s+(NOT\s+)?NULL$", p, re.IGNORECASE)
        if m_null:
            col = _strip_alias(m_null.group(1))
            op = "not.is.null" if m_null.group(2) else "is.null"
            filters.append((col, op))
            continue

        m_in = re.match(r"^([A-Za-z0-9_.]+)\s+IN\s*\((.+)\)$", p, re.IGNORECASE | re.DOTALL)
        if m_in:
            col = _strip_alias(m_in.group(1))
            raw_items = _split_top_level(m_in.group(2), ",")
            vals = [_parse_literal(item, params, param_idx) for item in raw_items]
            formatted = ",".join(str(v) for v in vals)
            filters.append((col, f"in.({formatted})"))
            continue

        m_like = re.match(r"^([A-Za-z0-9_.]+)\s+LIKE\s+(.+)$", p, re.IGNORECASE)
        if m_like:
            col = _strip_alias(m_like.group(1))
            val = str(_parse_literal(m_like.group(2), params, param_idx)).replace("%", "*")
            filters.append((col, f"ilike.{val}"))
            continue

        m_op = re.match(r"^([A-Za-z0-9_.]+)\s*(=|!=|<>|>=|<=|>|<)\s*(.+)$", p)
        if m_op:
            col = _strip_alias(m_op.group(1))
            op_raw = m_op.group(2)
            val = _parse_literal(m_op.group(3), params, param_idx)
            op_map = {
                "=": "eq",
                "!=": "neq",
                "<>": "neq",
                ">": "gt",
                "<": "lt",
                ">=": "gte",
                "<=": "lte",
            }
            filters.append((col, f"{op_map[op_raw]}.{_format_pg_val(val)}"))
            continue

        raise ValueError(f"Unsupported WHERE clause fragment: {p}")

    return filters


class SupabaseCursor:
    def __init__(self, conn: "SupabaseConnection"):
        self._conn = conn
        self._rows: List[SupabaseRow] = []
        self._pos = 0
        self.lastrowid: Optional[int] = None
        self.rowcount: int = 0

    def execute(self, sql: str, params: Tuple[Any, ...] = ()):
        self._rows = []
        self._pos = 0
        self.lastrowid = None
        self.rowcount = 0

        clean = " ".join(sql.strip().split())
        upper = clean.upper()
        param_list = list(params) if params is not None else []
        param_idx = [0]

        if upper.startswith(("CREATE ", "ALTER ", "PRAGMA ")):
            return self

        if upper.startswith("SELECT "):
            self._exec_select(clean, param_list, param_idx)
            return self

        if upper.startswith("INSERT "):
            self._exec_insert(clean, param_list, param_idx)
            return self

        if upper.startswith("UPDATE "):
            self._exec_update(clean, param_list, param_idx)
            return self

        if upper.startswith("DELETE "):
            self._exec_delete(clean, param_list, param_idx)
            return self

        raise ValueError(f"Unsupported SQL statement: {clean}")

    def _exec_select(self, sql: str, params: List[Any], param_idx: List[int]):
        m = re.match(
            r"^SELECT\s+(.+?)\s+FROM\s+([A-Za-z0-9_]+)(?:\s+[A-Za-z0-9_]+)?(?:\s+WHERE\s+(.+?))?(?:\s+ORDER\s+BY\s+(.+?))?(?:\s+LIMIT\s+(\?|\d+))?$",
            sql,
            re.IGNORECASE,
        )
        if not m:
            raise ValueError(f"Cannot parse SELECT: {sql}")

        cols_raw, table, where_raw, order_raw, limit_raw = m.groups()
        is_count = cols_raw.strip().upper().startswith("COUNT(")

        query_params: List[Tuple[str, str]] = []
        if where_raw:
            query_params.extend(_parse_where(where_raw, params, param_idx))

        if is_count:
            query_params.append(("select", "id" if table != "sesions" and table != "app_settings" else "*"))
            headers = {"Prefer": "count=exact", "Range": "0-0"}
            resp = self._conn.request("GET", f"/{table}", params=query_params, headers=headers)
            content_range = resp.headers.get("content-range", "0/0")
            total_str = content_range.split("/")[-1]
            total = int(total_str) if total_str.isdigit() else len(resp.json())
            self._rows = [SupabaseRow({"count": total})]
            self.rowcount = 1
            return

        if cols_raw.strip() == "*" or re.match(r"^[A-Za-z0-9_]+\.\*", cols_raw.strip()):
            query_params.append(("select", "*"))
        else:
            cols = []
            for c in _split_top_level(cols_raw, ","):
                c_clean = re.sub(r"\s+AS\s+[A-Za-z0-9_]+$", "", c.strip(), flags=re.IGNORECASE)
                if c_clean.startswith("'"):
                    continue
                cols.append(_strip_alias(c_clean))
            query_params.append(("select", ",".join(cols) if cols else "*"))

        if order_raw:
            order_parts = []
            for o in order_raw.split(","):
                tokens = o.strip().split()
                col = _strip_alias(tokens[0])
                direction = tokens[1].lower() if len(tokens) > 1 else "asc"
                order_parts.append(f"{col}.{direction}")
            query_params.append(("order", ",".join(order_parts)))

        if limit_raw:
            limit_val = _parse_literal(limit_raw, params, param_idx)
            query_params.append(("limit", str(int(limit_val))))

        resp = self._conn.request("GET", f"/{table}", params=query_params)
        data = resp.json()
        self._rows = [SupabaseRow(r) for r in data]
        self.rowcount = len(self._rows)

    def _exec_insert(self, sql: str, params: List[Any], param_idx: List[int]):
        is_ignore = bool(re.match(r"^INSERT\s+OR\s+IGNORE\s+INTO\s+", sql, re.IGNORECASE))
        is_replace = bool(re.match(r"^INSERT\s+OR\s+REPLACE\s+INTO\s+", sql, re.IGNORECASE))

        m = re.match(
            r"^INSERT\s+(?:OR\s+(?:IGNORE|REPLACE)\s+)?INTO\s+([A-Za-z0-9_]+)\s*\(([^)]+)\)\s*VALUES\s*\((.+?)\)(?:\s+ON\s+CONFLICT\s*\(([^)]+)\)\s+DO\s+UPDATE\s+SET\s+(.+))?$",
            sql,
            re.IGNORECASE,
        )
        if not m:
            raise ValueError(f"Cannot parse INSERT: {sql}")

        table, cols_raw, vals_raw, conflict_col, _ = m.groups()
        cols = [c.strip() for c in cols_raw.split(",")]
        val_tokens = _split_top_level(vals_raw, ",")
        if len(cols) != len(val_tokens):
            raise ValueError(f"INSERT column/value count mismatch: {sql}")

        payload = {}
        for col, tok in zip(cols, val_tokens):
            payload[col] = _parse_literal(tok, params, param_idx)

        headers = {"Prefer": "return=representation"}
        q_params: List[Tuple[str, str]] = []
        if is_ignore:
            headers["Prefer"] = "resolution=ignore-duplicates,return=representation"
        elif is_replace or conflict_col:
            headers["Prefer"] = "resolution=merge-duplicates,return=representation"
            if conflict_col:
                q_params.append(("on_conflict", conflict_col.strip()))
            elif table == "banned_hwids":
                q_params.append(("on_conflict", "hwid_val"))

        resp = self._conn.request("POST", f"/{table}", params=q_params, json=payload, headers=headers)
        rows = resp.json() if resp.text else []
        self.rowcount = len(rows)
        if rows and "id" in rows[0]:
            self.lastrowid = rows[0]["id"]

    def _exec_update(self, sql: str, params: List[Any], param_idx: List[int]):
        m = re.match(
            r"^UPDATE\s+([A-Za-z0-9_]+)\s+SET\s+(.+?)(?:\s+WHERE\s+(.+))?$",
            sql,
            re.IGNORECASE,
        )
        if not m:
            raise ValueError(f"Cannot parse UPDATE: {sql}")

        table, set_raw, where_raw = m.groups()
        assignments = _split_top_level(set_raw, ",")

        static_updates = {}
        expr_updates: List[Tuple[str, str, int]] = []

        for assign in assignments:
            col, expr = assign.split("=", 1)
            col = col.strip()
            expr = expr.strip()
            m_arith = re.match(r"^([A-Za-z0-9_]+)\s*(\+|\-)\s*(\?|\d+)$", expr)
            if m_arith and m_arith.group(1) == col:
                op = m_arith.group(2)
                delta = int(_parse_literal(m_arith.group(3), params, param_idx))
                expr_updates.append((col, op, delta))
            else:
                static_updates[col] = _parse_literal(expr, params, param_idx)

        filters: List[Tuple[str, str]] = []
        if where_raw:
            filters = _parse_where(where_raw, params, param_idx)
        else:
            filters = [("id", "gt.0")] if table != "sesions" and table != "app_settings" else [("is_active", "gte.0")]

        if expr_updates:
            sel_cols = ",".join(["id"] + [c for c, _, _ in expr_updates])
            get_resp = self._conn.request("GET", f"/{table}", params=filters + [("select", sel_cols)])
            matched = get_resp.json()
            if not matched:
                self.rowcount = 0
                return
            updated_count = 0
            for row in matched:
                patch_body = dict(static_updates)
                for col, op, delta in expr_updates:
                    cur_val = int(row.get(col) or 0)
                    patch_body[col] = cur_val + delta if op == "+" else cur_val - delta
                patch_resp = self._conn.request(
                    "PATCH",
                    f"/{table}",
                    params=[("id", f"eq.{row['id']}")] + filters,
                    json=patch_body,
                    headers={"Prefer": "return=representation"},
                )
                updated_count += len(patch_resp.json() if patch_resp.text else [])
            self.rowcount = updated_count
            return

        resp = self._conn.request(
            "PATCH",
            f"/{table}",
            params=filters,
            json=static_updates,
            headers={"Prefer": "return=representation"},
        )
        rows = resp.json() if resp.text else []
        self.rowcount = len(rows)

    def _exec_delete(self, sql: str, params: List[Any], param_idx: List[int]):
        m = re.match(
            r"^DELETE\s+FROM\s+([A-Za-z0-9_]+)(?:\s+WHERE\s+(.+))?$",
            sql,
            re.IGNORECASE,
        )
        if not m:
            raise ValueError(f"Cannot parse DELETE: {sql}")

        table, where_raw = m.groups()
        filters = _parse_where(where_raw, params, param_idx) if where_raw else [("id", "gt.0")]
        resp = self._conn.request(
            "DELETE",
            f"/{table}",
            params=filters,
            headers={"Prefer": "return=representation"},
        )
        rows = resp.json() if resp.text else []
        self.rowcount = len(rows)

    def fetchone(self) -> Optional[SupabaseRow]:
        if self._pos >= len(self._rows):
            return None
        row = self._rows[self._pos]
        self._pos += 1
        return row

    def fetchall(self) -> List[SupabaseRow]:
        res = self._rows[self._pos :]
        self._pos = len(self._rows)
        return res


_SHARED_CLIENT: Optional[httpx.Client] = None


def _get_http_client() -> httpx.Client:
    global _SHARED_CLIENT
    if _SHARED_CLIENT is None:
        _SHARED_CLIENT = httpx.Client(timeout=15.0)
    return _SHARED_CLIENT


class SupabaseConnection:
    def __init__(self, url: str, secret_key: str):
        self.base_url = url.rstrip("/") + "/rest/v1"
        self.storage_url = url.rstrip("/") + "/storage/v1"
        self.secret_key = secret_key

    def cursor(self) -> SupabaseCursor:
        return SupabaseCursor(self)

    def commit(self):
        return None

    def close(self):
        return None

    def request(
        self,
        method: str,
        path: str,
        params: Optional[List[Tuple[str, str]]] = None,
        json: Any = None,
        headers: Optional[dict] = None,
    ) -> httpx.Response:
        req_headers = {
            "apikey": self.secret_key,
            "Authorization": f"Bearer {self.secret_key}",
            "Content-Type": "application/json",
        }
        if headers:
            req_headers.update(headers)

        client = _get_http_client()
        resp = client.request(method, self.base_url + path, params=params, json=json, headers=req_headers)
        if resp.status_code == 409:
            raise sqlite3.IntegrityError(resp.text)
        if resp.status_code >= 400:
            raise RuntimeError(f"Supabase REST error {resp.status_code}: {resp.text}")
        return resp


def is_supabase_enabled() -> bool:
    return bool(os.getenv("SUPABASE_URL") and os.getenv("SUPABASE_SECRET_KEY"))


def storage_upload_bytes(bucket: str, object_path: str, data: bytes) -> bool:
    url = os.getenv("SUPABASE_URL", "").rstrip("/")
    key = os.getenv("SUPABASE_SECRET_KEY", "")
    if not url or not key:
        return False
    client = _get_http_client()
    resp = client.post(
        f"{url}/storage/v1/object/{bucket}/{object_path}",
        content=data,
        headers={
            "apikey": key,
            "Authorization": f"Bearer {key}",
            "Content-Type": "application/octet-stream",
            "x-upsert": "true",
        },
    )
    return resp.status_code < 300


def storage_download_bytes(bucket: str, object_path: str) -> Optional[bytes]:
    url = os.getenv("SUPABASE_URL", "").rstrip("/")
    key = os.getenv("SUPABASE_SECRET_KEY", "")
    if not url or not key:
        return None
    client = _get_http_client()
    resp = client.get(
        f"{url}/storage/v1/object/{bucket}/{object_path}",
        headers={
            "apikey": key,
            "Authorization": f"Bearer {key}",
        },
    )
    if resp.status_code == 200:
        return resp.content
    return None


def storage_delete_object(bucket: str, object_path: str) -> None:
    url = os.getenv("SUPABASE_URL", "").rstrip("/")
    key = os.getenv("SUPABASE_SECRET_KEY", "")
    if not url or not key:
        return
    client = _get_http_client()
    client.delete(
        f"{url}/storage/v1/object/{bucket}/{object_path}",
        headers={
            "apikey": key,
            "Authorization": f"Bearer {key}",
        },
    )
