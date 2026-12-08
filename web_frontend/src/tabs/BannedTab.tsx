import React, { useState, useEffect } from "react";
import { api } from "../api";
import type { BannedHwid, UserSession } from "../api";
import { ShieldAlert, RefreshCw, Trash2 } from "lucide-react";

interface Props {
  user: UserSession;
}

export const BannedTab: React.FC<Props> = () => {
  const [rows, setRows] = useState<BannedHwid[]>([]);
  const [loading, setLoading] = useState(false);
  const [busyId, setBusyId] = useState<number | null>(null);

  const load = async () => {
    try {
      setLoading(true);
      setRows(await api.getBanned());
    } catch (e) {
      console.error(e);
    } finally {
      setLoading(false);
    }
  };

  useEffect(() => {
    load();
  }, []);

  const handleUnban = async (row: BannedHwid) => {
    if (!window.confirm(`Unban ${row.hwid_val}?`)) return;
    try {
      setBusyId(row.id);
      await api.unbanHwid(row.hwid_val);
      await load();
    } catch (err: any) {
      alert(err.message || "Failed to unban");
    } finally {
      setBusyId(null);
    }
  };

  return (
    <div className="animate-fade-in" style={{ display: "flex", flexDirection: "column", gap: "18px" }}>
      <div style={{ display: "flex", alignItems: "center", justifyContent: "space-between" }}>
        <div style={{ display: "flex", alignItems: "center", gap: "10px" }}>
          <ShieldAlert size={18} color="#f87171" />
          <h2 style={{ fontSize: "18px", fontWeight: 600, color: "#ffffff" }}>Banned HWIDs</h2>
          <span style={{ fontSize: "12px", color: "#666666" }}>{rows.length} banned</span>
        </div>
        <button
          onClick={load}
          style={{
            backgroundColor: "#161616",
            border: "1px solid #282828",
            color: "#cccccc",
            borderRadius: "4px",
            padding: "6px 12px",
            fontSize: "12px",
            display: "flex",
            alignItems: "center",
            gap: "6px",
            cursor: "pointer",
          }}
        >
          <RefreshCw size={13} /> Refresh
        </button>
      </div>

      <div style={{ backgroundColor: "#111111", border: "1px solid #202020", borderRadius: "6px", overflow: "hidden" }}>
        <table style={{ width: "100%", borderCollapse: "collapse", textAlign: "left", fontSize: "13px" }}>
          <thead>
            <tr style={{ borderBottom: "1px solid #222222", backgroundColor: "#0d0d0d", color: "#666666" }}>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>HWID</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Reason</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Banned</th>
              <th style={{ padding: "12px 16px", fontWeight: 500, textAlign: "right" }}>Actions</th>
            </tr>
          </thead>
          <tbody>
            {rows.length === 0 ? (
              <tr>
                <td colSpan={4} style={{ padding: "28px", textAlign: "center", color: "#666666" }}>
                  {loading ? "Loading..." : "No banned HWIDs"}
                </td>
              </tr>
            ) : (
              rows.map((row) => (
                <tr key={row.id} style={{ borderBottom: "1px solid #1a1a1a" }}>
                  <td style={{ padding: "12px 16px", fontFamily: "var(--font-mono)", fontSize: "12px", color: "#ffffff" }}>
                    {row.hwid_val}
                  </td>
                  <td style={{ padding: "12px 16px", color: "#999999", fontSize: "12px" }}>{row.reason || "not specified"}</td>
                  <td style={{ padding: "12px 16px", color: "#888888", fontSize: "12px" }}>
                    {new Date(row.banned_at * 1000).toLocaleString()}
                  </td>
                  <td style={{ padding: "12px 16px", textAlign: "right" }}>
                    <button
                      onClick={() => handleUnban(row)}
                      disabled={busyId === row.id}
                      style={{
                        backgroundColor: "#161616",
                        border: "1px solid #333333",
                        color: "#ffffff",
                        borderRadius: "4px",
                        padding: "4px 10px",
                        fontSize: "11px",
                        cursor: busyId === row.id ? "default" : "pointer",
                        display: "inline-flex",
                        alignItems: "center",
                        gap: "4px",
                      }}
                    >
                      <Trash2 size={11} /> Unban
                    </button>
                  </td>
                </tr>
              ))
            )}
          </tbody>
        </table>
      </div>
    </div>
  );
};
