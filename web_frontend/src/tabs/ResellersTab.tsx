import React, { useState, useEffect } from "react";
import { api } from "../api";
import type { ResellerItem, UserSession } from "../api";
import { CustomInput } from "../components/CustomInput";
import { CustomCheckbox } from "../components/CustomCheckbox";
import { CustomModal } from "../components/CustomModal";
import { Plus, Copy, Check, Trash2 } from "lucide-react";

interface Props {
  user: UserSession;
}

export const ResellersTab: React.FC<Props> = ({ user }) => {
  const [resellers, setResellers] = useState<ResellerItem[]>([]);
  const [loading, setLoading] = useState(false);
  const [copiedSecretId, setCopiedSecretId] = useState<number | null>(null);

  const [createModalOpen, setCreateModalOpen] = useState(false);
  const [name, setName] = useState("");
  const [email, setEmail] = useState("");
  const [password, setPassword] = useState("");
  const [balance, setBalance] = useState("50");
  const [isUnlimited, setIsUnlimited] = useState(false);
  const [canResetHwid, setCanResetHwid] = useState(true);
  const [canDisableHwid, setCanDisableHwid] = useState(false);
  const [canBanKeys, setCanBanKeys] = useState(false);
  const [createError, setCreateError] = useState("");

  const [editModalOpen, setEditModalOpen] = useState(false);
  const [selectedReseller, setSelectedReseller] = useState<ResellerItem | null>(null);
  const [editBalance, setEditBalance] = useState("50");
  const [editUnlimited, setEditUnlimited] = useState(false);
  const [editResetHwid, setEditResetHwid] = useState(true);
  const [editDisableHwid, setEditDisableHwid] = useState(false);
  const [editBanKeys, setEditBanKeys] = useState(false);
  const [editActive, setEditActive] = useState(true);

  const [deleteModalOpen, setDeleteModalOpen] = useState(false);
  const [deleteTarget, setDeleteTarget] = useState<ResellerItem | null>(null);
  const [deleteKeysToo, setDeleteKeysToo] = useState(false);
  const [deleteError, setDeleteError] = useState("");
  const [deleting, setDeleting] = useState(false);

  const loadResellers = async () => {
    if (user.role !== "admin") return;
    try {
      setLoading(true);
      const data = await api.getResellers();
      setResellers(data);
    } catch (e) {
      console.error(e);
    } finally {
      setLoading(false);
    }
  };

  useEffect(() => {
    loadResellers();
  }, []);

  const handleCopySecret = (id: number, secret: string) => {
    navigator.clipboard.writeText(secret);
    setCopiedSecretId(id);
    setTimeout(() => setCopiedSecretId(null), 1500);
  };

  const handleCreate = async (e: React.FormEvent) => {
    e.preventDefault();
    setCreateError("");
    if (!name || !email || !password) {
      setCreateError("Name, Email, and Password are required");
      return;
    }
    try {
      await api.createReseller({
        reseller_name: name,
        email,
        password,
        balance_keys: parseInt(balance) || 0,
        is_unlimited: isUnlimited,
        can_reset_hwid: canResetHwid,
        can_disable_hwid: canDisableHwid,
        can_ban_keys: canBanKeys,
      });
      setCreateModalOpen(false);
      setName("");
      setEmail("");
      setPassword("");
      loadResellers();
    } catch (err: any) {
      setCreateError(err.message || "Failed to create reseller");
    }
  };

  const handleSaveEdit = async () => {
    if (!selectedReseller) return;
    try {
      await api.updateReseller({
        reseller_id: selectedReseller.id,
        balance_keys: parseInt(editBalance) || 0,
        is_unlimited: editUnlimited,
        can_reset_hwid: editResetHwid,
        can_disable_hwid: editDisableHwid,
        can_ban_keys: editBanKeys,
        is_active: editActive,
      });
      setEditModalOpen(false);
      loadResellers();
    } catch (err: any) {
      alert(err.message);
    }
  };

  const handleDelete = async () => {
    if (!deleteTarget) return;
    setDeleteError("");
    setDeleting(true);
    try {
      await api.deleteReseller(deleteTarget.id, deleteKeysToo);
      setDeleteModalOpen(false);
      setDeleteTarget(null);
      setDeleteKeysToo(false);
      loadResellers();
    } catch (err: any) {
      setDeleteError(err.message || "Failed to delete reseller");
    } finally {
      setDeleting(false);
    }
  };

  if (user.role !== "admin") {
    return (
      <div style={{ padding: "40px", textAlign: "center", color: "#666666" }}>
        Admin required.
      </div>
    );
  }

  return (
    <div className="animate-fade-in" style={{ display: "flex", flexDirection: "column", gap: "16px" }}>
      <div style={{ display: "flex", alignItems: "center", justifyContent: "space-between" }}>
        <div>
          <h2 style={{ fontSize: "18px", fontWeight: 600, color: "#ffffff" }}>
            Resellers
          </h2>
        </div>

        <button
          onClick={() => {
            setCreateError("");
            setCreateModalOpen(true);
          }}
          style={{
            display: "flex",
            alignItems: "center",
            gap: "6px",
            backgroundColor: "#ffffff",
            color: "#000000",
            border: "none",
            borderRadius: "4px",
            padding: "0 14px",
            height: "38px",
            fontSize: "13px",
            fontWeight: 500,
            cursor: "pointer",
          }}
        >
          <Plus size={15} strokeWidth={2.5} />
          <span>New Reseller</span>
        </button>
      </div>

      <div
        style={{
          backgroundColor: "#111111",
          border: "1px solid #202020",
          borderRadius: "6px",
          overflow: "hidden",
        }}
      >
        <table style={{ width: "100%", borderCollapse: "collapse", textAlign: "left", fontSize: "13px" }}>
          <thead>
            <tr style={{ borderBottom: "1px solid #222222", backgroundColor: "#0d0d0d", color: "#666666" }}>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Name</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Email</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Secret</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Key Limit</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Permissions</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Total Keys</th>
              <th style={{ padding: "12px 16px", fontWeight: 500, textAlign: "right" }}>Actions</th>
            </tr>
          </thead>
          <tbody>
            {resellers.length === 0 ? (
              <tr>
                <td colSpan={7} style={{ padding: "32px", textAlign: "center", color: "#666666" }}>
                  {loading ? "Loading..." : "No resellers"}
                </td>
              </tr>
            ) : (
              resellers.map((r) => (
                <tr
                  key={r.id}
                  style={{
                    borderBottom: "1px solid #1a1a1a",
                    transition: "background-color 0.1s ease",
                  }}
                  onMouseEnter={(e) => (e.currentTarget.style.backgroundColor = "#141414")}
                  onMouseLeave={(e) => (e.currentTarget.style.backgroundColor = "transparent")}
                >
                  <td style={{ padding: "12px 16px", color: "#ffffff", fontWeight: 500 }}>
                    {r.reseller_name}
                  </td>
                  <td style={{ padding: "12px 16px", color: "#aaaaaa" }}>
                    {r.email}
                  </td>
                  <td style={{ padding: "12px 16px" }}>
                    <div style={{ display: "flex", alignItems: "center", gap: "6px" }}>
                      <span
                        className="secret-blur"
                        title="Hover to reveal secret"
                        style={{
                          fontSize: "11px",
                          fontFamily: "var(--font-mono)",
                          color: "#888888",
                          backgroundColor: "#181818",
                          padding: "2px 6px",
                          borderRadius: "3px",
                          border: "1px solid #282828",
                        }}
                      >
                        {r.token_secret ? `${r.token_secret.substring(0, 16)}...` : "none"}
                      </span>
                      {r.token_secret && (
                        <button
                          onClick={() => handleCopySecret(r.id, r.token_secret)}
                          style={{
                            background: "none",
                            border: "none",
                            color: copiedSecretId === r.id ? "#ffffff" : "#666666",
                            cursor: "pointer",
                            padding: "2px",
                          }}
                          title="Copy Full 32-char Secret Key"
                        >
                          {copiedSecretId === r.id ? <Check size={13} /> : <Copy size={13} />}
                        </button>
                      )}
                    </div>
                  </td>
                  <td style={{ padding: "12px 16px" }}>
                    <span
                      style={{
                        fontSize: "12px",
                        fontFamily: "var(--font-mono)",
                        color: r.is_unlimited ? "#ffffff" : "#cccccc",
                      }}
                    >
                      {r.is_unlimited ? "Unlimited" : `${r.balance_keys} keys`}
                    </span>
                  </td>
                  <td style={{ padding: "12px 16px" }}>
                    <div style={{ display: "flex", gap: "6px" }}>
                      {r.can_reset_hwid && (
                        <span style={badgeStyle}>HWID Reset</span>
                      )}
                      {r.can_disable_hwid && (
                        <span style={badgeStyle}>HWID Unlock</span>
                      )}
                      {r.can_ban_keys && (
                        <span style={badgeStyle}>Ban Keys</span>
                      )}
                      {!r.can_reset_hwid && !r.can_disable_hwid && !r.can_ban_keys && (
                        <span style={{ fontSize: "11px", color: "#444444" }}>Standard</span>
                      )}
                    </div>
                  </td>
                  <td style={{ padding: "12px 16px", color: "#888888" }}>
                    {r.total_keys_created}
                  </td>
                  <td style={{ padding: "12px 16px", textAlign: "right" }}>
                    <div style={{ display: "inline-flex", alignItems: "center", gap: "6px" }}>
                    <button
                      onClick={() => {
                        setSelectedReseller(r);
                        setEditBalance(r.balance_keys.toString());
                        setEditUnlimited(r.is_unlimited);
                        setEditResetHwid(r.can_reset_hwid);
                        setEditDisableHwid(r.can_disable_hwid);
                        setEditBanKeys(r.can_ban_keys);
                        setEditActive(r.is_active);
                        setEditModalOpen(true);
                      }}
                      style={{
                        backgroundColor: "#181818",
                        border: "1px solid #282828",
                        color: "#aaaaaa",
                        borderRadius: "3px",
                        padding: "4px 8px",
                        fontSize: "12px",
                        cursor: "pointer",
                      }}
                    >
                      Edit
                    </button>
                    <button
                      title="Delete reseller"
                      onClick={() => {
                        setDeleteTarget(r);
                        setDeleteKeysToo(false);
                        setDeleteError("");
                        setDeleteModalOpen(true);
                      }}
                      style={{
                        backgroundColor: "#181818",
                        border: "1px solid #282828",
                        color: "#993333",
                        borderRadius: "3px",
                        padding: "4px 6px",
                        fontSize: "12px",
                        cursor: "pointer",
                        display: "flex",
                        alignItems: "center",
                      }}
                    >
                      <Trash2 size={13} />
                    </button>
                    </div>
                  </td>
                </tr>
              ))
            )}
          </tbody>
        </table>
      </div>

      <CustomModal
        isOpen={createModalOpen}
        onClose={() => setCreateModalOpen(false)}
        title="Create Reseller"
      >
        <form onSubmit={handleCreate} style={{ display: "flex", flexDirection: "column", gap: "14px" }}>
          <CustomInput
            label="Name"
            placeholder="e.g. AlphaReseller"
            value={name}
            onChange={(e) => setName(e.target.value)}
          />

          <CustomInput
            label="Email"
            type="email"
            placeholder="reseller@domain.com"
            value={email}
            onChange={(e) => setEmail(e.target.value)}
          />

          <CustomInput
            label="Password"
            type="password"
            placeholder="••••••••••••"
            value={password}
            onChange={(e) => setPassword(e.target.value)}
          />

          <CustomInput
            label="Key Limit"
            type="number"
            disabled={isUnlimited}
            value={balance}
            onChange={(e) => setBalance(e.target.value)}
          />

          <div style={{ borderTop: "1px solid #222222", paddingTop: "12px", display: "flex", flexDirection: "column", gap: "10px" }}>
            <CustomCheckbox
              label="Unlimited Keys"
              checked={isUnlimited}
              onChange={setIsUnlimited}
            />

            <CustomCheckbox
              label="Allow HWID Reset"
              checked={canResetHwid}
              onChange={setCanResetHwid}
            />

            <CustomCheckbox
              label="Allow Disabling HWID Lock"
              description="Lets the reseller create and toggle keys with HWID lock turned off"
              checked={canDisableHwid}
              onChange={setCanDisableHwid}
            />

            <CustomCheckbox
              label="Allow Key Banning"
              checked={canBanKeys}
              onChange={setCanBanKeys}
            />
          </div>

          {createError && (
            <div style={{ fontSize: "12px", color: "#dd5555", backgroundColor: "#1e1010", padding: "8px 12px", borderRadius: "4px" }}>
              {createError}
            </div>
          )}

          <div style={{ display: "flex", justifyContent: "flex-end", gap: "8px", marginTop: "8px" }}>
            <button
              type="button"
              onClick={() => setCreateModalOpen(false)}
              style={modalCancelBtnStyle}
            >
              Cancel
            </button>
            <button type="submit" style={modalSubmitBtnStyle}>
              Create Reseller
            </button>
          </div>
        </form>
      </CustomModal>

      <CustomModal
        isOpen={editModalOpen}
        onClose={() => setEditModalOpen(false)}
        title="Edit Reseller"
      >
        {selectedReseller && (
          <div style={{ display: "flex", flexDirection: "column", gap: "14px" }}>
            <div style={{ fontSize: "12px", color: "#666666" }}>
              Editing: <span style={{ color: "#ffffff", fontWeight: 500 }}>{selectedReseller.reseller_name}</span> ({selectedReseller.email})
            </div>

            <CustomInput
              label="Key Limit"
              type="number"
              disabled={editUnlimited}
              value={editBalance}
              onChange={(e) => setEditBalance(e.target.value)}
            />

            <div style={{ display: "flex", flexDirection: "column", gap: "10px", borderTop: "1px solid #222222", paddingTop: "12px" }}>
              <CustomCheckbox
                label="Unlimited Keys"
                checked={editUnlimited}
                onChange={setEditUnlimited}
              />
              <CustomCheckbox
                label="Allow HWID Reset"
                checked={editResetHwid}
                onChange={setEditResetHwid}
              />
              <CustomCheckbox
                label="Allow Disabling HWID Lock"
                description="Lets the reseller create and toggle keys with HWID lock turned off"
                checked={editDisableHwid}
                onChange={setEditDisableHwid}
              />
              <CustomCheckbox
                label="Allow Key Banning"
                checked={editBanKeys}
                onChange={setEditBanKeys}
              />
              <CustomCheckbox
                label="Account Active"
                checked={editActive}
                onChange={setEditActive}
              />
            </div>

            <div style={{ display: "flex", justifyContent: "flex-end", gap: "8px", marginTop: "8px" }}>
              <button
                type="button"
                onClick={() => setEditModalOpen(false)}
                style={modalCancelBtnStyle}
              >
                Cancel
              </button>
              <button type="button" onClick={handleSaveEdit} style={modalSubmitBtnStyle}>
                Save Changes
              </button>
            </div>
          </div>
        )}
      </CustomModal>

      <CustomModal
        isOpen={deleteModalOpen}
        onClose={() => {
          if (!deleting) setDeleteModalOpen(false);
        }}
        title="Delete Reseller"
      >
        {deleteTarget && (
          <div style={{ display: "flex", flexDirection: "column", gap: "14px" }}>
            <div style={{ fontSize: "13px", color: "#cccccc", lineHeight: 1.6 }}>
              Delete{" "}
              <span style={{ color: "#ffffff", fontWeight: 600 }}>
                {deleteTarget.reseller_name}
              </span>{" "}
              permanently? Their web sessions will be terminated immediately.
            </div>

            <CustomCheckbox
              label="Also delete all license keys created by this reseller"
              checked={deleteKeysToo}
              onChange={setDeleteKeysToo}
            />

            <div style={{ fontSize: "12px", color: "#777777", lineHeight: 1.5 }}>
              {deleteKeysToo
                ? "All of their license keys and active sessions will be destroyed. This cannot be undone."
                : "Their license keys will be moved to the owner account and stay valid."}
            </div>

            {deleteError && (
              <div style={{ fontSize: "12px", color: "#dd5555", backgroundColor: "#1e1010", padding: "8px 12px", borderRadius: "4px" }}>
                {deleteError}
              </div>
            )}

            <div style={{ display: "flex", justifyContent: "flex-end", gap: "8px", marginTop: "8px" }}>
              <button
                type="button"
                onClick={() => setDeleteModalOpen(false)}
                disabled={deleting}
                style={modalCancelBtnStyle}
              >
                Cancel
              </button>
              <button
                type="button"
                onClick={handleDelete}
                disabled={deleting}
                style={{
                  ...modalSubmitBtnStyle,
                  backgroundColor: "#c0392b",
                  color: "#ffffff",
                  opacity: deleting ? 0.6 : 1,
                }}
              >
                {deleting ? "Deleting..." : "Delete Reseller"}
              </button>
            </div>
          </div>
        )}
      </CustomModal>
    </div>
  );
};

const badgeStyle: React.CSSProperties = {
  fontSize: "11px",
  backgroundColor: "#181818",
  border: "1px solid #282828",
  color: "#aaaaaa",
  padding: "2px 6px",
  borderRadius: "3px",
};

const modalCancelBtnStyle: React.CSSProperties = {
  backgroundColor: "transparent",
  border: "1px solid #333333",
  color: "#aaaaaa",
  padding: "0 14px",
  height: "36px",
  borderRadius: "4px",
  fontSize: "13px",
  cursor: "pointer",
};

const modalSubmitBtnStyle: React.CSSProperties = {
  backgroundColor: "#ffffff",
  border: "none",
  color: "#000000",
  padding: "0 16px",
  height: "36px",
  borderRadius: "4px",
  fontSize: "13px",
  fontWeight: 500,
  cursor: "pointer",
};
