import React, { useState, useEffect } from "react";
import { api } from "../api";
import type { LicenseItem, UserSession } from "../api";
import { CustomInput } from "../components/CustomInput";
import { CustomSelect } from "../components/CustomSelect";
import type { OptionItem } from "../components/CustomSelect";
import { CustomModal } from "../components/CustomModal";
import { CustomCheckbox } from "../components/CustomCheckbox";
import { Search, Plus, Copy, Check, RotateCcw, Slash, Edit2, Trash2, Lock, Unlock } from "lucide-react";

interface Props {
  user: UserSession;
}

const UNIT_OPTIONS: OptionItem[] = [
  { value: "hours", label: "Hours" },
  { value: "days", label: "Days" },
  { value: "weeks", label: "Weeks" },
  { value: "months", label: "Months" },
  { value: "years", label: "Years" },
  { value: "lifetime", label: "Lifetime" },
];

export const LicensesTab: React.FC<Props> = ({ user }) => {
  const [licenses, setLicenses] = useState<LicenseItem[]>([]);
  const [search, setSearch] = useState("");
  const [loading, setLoading] = useState(false);
  const [copiedKey, setCopiedKey] = useState<string | null>(null);

  const [createModalOpen, setCreateModalOpen] = useState(false);
  const [newNickname, setNewNickname] = useState("");
  const [newPrefix, setNewPrefix] = useState("HYBRID-");
  const [newUnit, setNewUnit] = useState("weeks");
  const [newAmount, setNewAmount] = useState("1");
  const [newHwidLock, setNewHwidLock] = useState(true);
  const [createError, setCreateError] = useState("");

  const [editModalOpen, setEditModalOpen] = useState(false);
  const [selectedKey, setSelectedKey] = useState<LicenseItem | null>(null);
  const [editNickname, setEditNickname] = useState("");
  const [editUnit, setEditUnit] = useState("days");
  const [editAmount, setEditAmount] = useState("");
  const [editHwidLock, setEditHwidLock] = useState(true);

  const canManageHwidLock = user.role === "admin" || !!user.can_disable_hwid;

  const loadLicenses = async () => {
    try {
      setLoading(true);
      const data = await api.getLicenses(search);
      setLicenses(data);
    } catch (e) {
      console.error(e);
    } finally {
      setLoading(false);
    }
  };

  useEffect(() => {
    const timer = setTimeout(() => {
      loadLicenses();
    }, 200);
    return () => clearTimeout(timer);
  }, [search]);

  const handleCopy = (key: string) => {
    navigator.clipboard.writeText(key);
    setCopiedKey(key);
    setTimeout(() => setCopiedKey(null), 1500);
  };

  const handleCreate = async (e: React.FormEvent) => {
    e.preventDefault();
    setCreateError("");
    try {
      const amt = newUnit === "lifetime" ? 1 : Math.max(1, parseInt(newAmount) || 1);
      await api.createLicense(
        newNickname || "Customer",
        newUnit,
        amt,
        newPrefix || "HYBRID-",
        5,
        newHwidLock
      );
      setCreateModalOpen(false);
      setNewNickname("");
      setNewUnit("weeks");
      setNewAmount("1");
      setNewHwidLock(true);
      loadLicenses();
    } catch (err: any) {
      setCreateError(err.message || "Failed to create license");
    }
  };

  const handleAction = async (key: string, action: "ban" | "reset_hwid") => {
    try {
      await api.updateLicense(key, action);
      loadLicenses();
    } catch (err: any) {
      alert(err.message);
    }
  };

  const handleToggleHwidLock = async (lic: LicenseItem) => {
    try {
      await api.updateLicense(lic.licesne_key, undefined, undefined, undefined, !lic.hwid_lock);
      loadLicenses();
    } catch (err: any) {
      alert(err.message);
    }
  };

  const handleDelete = async (key: string) => {
    if (!confirm(`Delete license ${key}?`)) return;
    try {
      await api.deleteLicense(key);
      loadLicenses();
    } catch (err: any) {
      alert(err.message);
    }
  };

  const handleSaveEdit = async () => {
    if (!selectedKey) return;
    try {
      if (editNickname !== selectedKey.user_label) {
        await api.updateLicense(selectedKey.licesne_key, undefined, editNickname);
      }
      if (editAmount) {
        const amt = parseInt(editAmount) || 0;
        let daysToAdd = amt;
        if (editUnit === "hours") daysToAdd = Math.max(1, Math.round(amt / 24));
        else if (editUnit === "days") daysToAdd = amt;
        else if (editUnit === "weeks") daysToAdd = amt * 7;
        else if (editUnit === "months") daysToAdd = amt * 30;
        else if (editUnit === "years") daysToAdd = amt * 365;
        else if (editUnit === "lifetime") daysToAdd = 365 * 50;

        await api.updateLicense(selectedKey.licesne_key, "extend", undefined, daysToAdd);
      }
      if (canManageHwidLock && editHwidLock !== selectedKey.hwid_lock) {
        await api.updateLicense(selectedKey.licesne_key, undefined, undefined, undefined, editHwidLock);
      }
      setEditModalOpen(false);
      loadLicenses();
    } catch (err: any) {
      alert(err.message);
    }
  };

  const formatDate = (ts: number) => {
    if (!ts) return "Never";
    return new Date(ts * 1000).toLocaleDateString("en-US", {
      month: "short",
      day: "numeric",
      year: "numeric",
    });
  };

  return (
    <div className="animate-fade-in" style={{ display: "flex", flexDirection: "column", gap: "16px" }}>
      <div style={{ display: "flex", alignItems: "center", justifyContent: "space-between", gap: "12px" }}>
        <div style={{ position: "relative", width: "320px" }}>
          <Search size={14} color="#666666" style={{ position: "absolute", left: "12px", top: "12px" }} />
          <CustomInput
            placeholder="Search key, nickname, or HWID..."
            value={search}
            onChange={(e) => setSearch(e.target.value)}
            style={{ paddingLeft: "34px" }}
          />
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
            transition: "opacity 0.12s ease",
          }}
          onMouseEnter={(e) => (e.currentTarget.style.opacity = "0.9")}
          onMouseLeave={(e) => (e.currentTarget.style.opacity = "1")}
        >
          <Plus size={15} strokeWidth={2.5} />
          <span>New Key</span>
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
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Nickname</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>License Key</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>HWID Status</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Status</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Expires</th>
              <th style={{ padding: "12px 16px", fontWeight: 500, textAlign: "right" }}>Actions</th>
            </tr>
          </thead>
          <tbody>
            {licenses.length === 0 ? (
              <tr>
                <td colSpan={6} style={{ padding: "32px", textAlign: "center", color: "#666666" }}>
                  {loading ? "Loading..." : "No keys found"}
                </td>
              </tr>
            ) : (
              licenses.map((lic) => {
                const isBanned = lic.status === "banned";
                const isExpired = lic.is_expirted;

                return (
                  <tr
                    key={lic.licesne_key}
                    style={{
                      borderBottom: "1px solid #1a1a1a",
                      transition: "background-color 0.1s ease",
                    }}
                    onMouseEnter={(e) => (e.currentTarget.style.backgroundColor = "#141414")}
                    onMouseLeave={(e) => (e.currentTarget.style.backgroundColor = "transparent")}
                  >
                    <td style={{ padding: "12px 16px", color: "#ffffff", fontWeight: 500 }}>
                      {lic.user_label}
                    </td>
                    <td style={{ padding: "12px 16px" }}>
                      <div style={{ display: "flex", alignItems: "center", gap: "8px" }}>
                        <span
                          style={{
                            fontFamily: "var(--font-mono)",
                            fontSize: "12px",
                            color: "#dddddd",
                            backgroundColor: "#181818",
                            padding: "3px 6px",
                            borderRadius: "3px",
                            border: "1px solid #282828",
                          }}
                        >
                          {lic.licesne_key}
                        </span>
                        <button
                          onClick={() => handleCopy(lic.licesne_key)}
                          style={{
                            background: "none",
                            border: "none",
                            color: copiedKey === lic.licesne_key ? "#ffffff" : "#666666",
                            cursor: "pointer",
                            padding: "2px",
                          }}
                        >
                          {copiedKey === lic.licesne_key ? <Check size={14} /> : <Copy size={14} />}
                        </button>
                      </div>
                    </td>
                    <td style={{ padding: "12px 16px" }}>
                      {!lic.hwid_lock ? (
                        <span style={{ fontSize: "12px", color: "#666666" }}>Lock Disabled</span>
                      ) : lic.hwid_val ? (
                        <span style={{ fontFamily: "var(--font-mono)", fontSize: "11px", color: "#888888" }}>
                          {lic.hwid_val.substring(0, 12)}...
                        </span>
                      ) : (
                        <span style={{ fontSize: "12px", color: "#444444" }}>Unlocked</span>
                      )}
                    </td>
                    <td style={{ padding: "12px 16px" }}>
                      <span
                        style={{
                          fontSize: "11px",
                          fontWeight: 500,
                          padding: "2px 8px",
                          borderRadius: "3px",
                          border: isBanned
                            ? "1px solid #552222"
                            : isExpired
                            ? "1px solid #444444"
                            : "1px solid #333333",
                          color: isBanned ? "#dd5555" : isExpired ? "#888888" : "#ffffff",
                          backgroundColor: "#111111",
                        }}
                      >
                        {isBanned ? "Banned" : isExpired ? "Expired" : "Active"}
                      </span>
                    </td>
                    <td style={{ padding: "12px 16px", color: "#888888", fontSize: "12px" }}>
                      {formatDate(lic.expirty_timestamp)}
                    </td>
                    <td style={{ padding: "12px 16px", textAlign: "right" }}>
                      <div style={{ display: "inline-flex", alignItems: "center", gap: "6px" }}>
                        <button
                          title="Edit Nickname or Expiry"
                          onClick={() => {
                            setSelectedKey(lic);
                            setEditNickname(lic.user_label);
                            setEditUnit("days");
                            setEditAmount("");
                            setEditHwidLock(lic.hwid_lock);
                            setEditModalOpen(true);
                          }}
                          style={actionBtnStyle}
                        >
                          <Edit2 size={13} />
                        </button>

                        {canManageHwidLock && (
                          <button
                            title={lic.hwid_lock ? "Disable HWID Lock" : "Enable HWID Lock"}
                            onClick={() => handleToggleHwidLock(lic)}
                            style={{ ...actionBtnStyle, color: lic.hwid_lock ? "#777777" : "#dd5555" }}
                          >
                            {lic.hwid_lock ? <Lock size={13} /> : <Unlock size={13} />}
                          </button>
                        )}

                        {(user.role === "admin" || user.can_reset_hwid) && (
                          <button
                            title="Reset HWID"
                            onClick={() => handleAction(lic.licesne_key, "reset_hwid")}
                            style={actionBtnStyle}
                          >
                            <RotateCcw size={13} />
                          </button>
                        )}

                        {(user.role === "admin" || user.can_ban_keys) && (
                          <button
                            title={isBanned ? "Unban Key" : "Ban Key"}
                            onClick={() => handleAction(lic.licesne_key, "ban")}
                            style={{
                              ...actionBtnStyle,
                              color: isBanned ? "#dd5555" : "#777777",
                            }}
                          >
                            <Slash size={13} />
                          </button>
                        )}

                        <button
                          title="Delete Key"
                          onClick={() => handleDelete(lic.licesne_key)}
                          style={{ ...actionBtnStyle, color: "#993333" }}
                        >
                          <Trash2 size={13} />
                        </button>
                      </div>
                    </td>
                  </tr>
                );
              })
            )}
          </tbody>
        </table>
      </div>

      <CustomModal
        isOpen={createModalOpen}
        onClose={() => setCreateModalOpen(false)}
        title="Generate License Key"
      >
        <form onSubmit={handleCreate} style={{ display: "flex", flexDirection: "column", gap: "14px" }}>
          <CustomInput
            label="Nickname"
            placeholder="e.g. John Doe / Customer"
            value={newNickname}
            onChange={(e) => setNewNickname(e.target.value)}
          />

          <CustomInput
            label="License Starter / Prefix"
            placeholder="e.g. TENZO- or HYBRID-"
            value={newPrefix}
            onChange={(e) => setNewPrefix(e.target.value)}
          />

          <div>
            <label style={{ display: "block", fontSize: "12px", fontWeight: 500, color: "#aaaaaa", marginBottom: "6px" }}>
              Expiry Duration
            </label>
            <div style={{ display: "grid", gridTemplateColumns: newUnit === "lifetime" ? "1fr" : "1fr 1fr", gap: "10px" }}>
              {newUnit !== "lifetime" && (
                <CustomInput
                  placeholder="Number"
                  type="number"
                  min="1"
                  value={newAmount}
                  onChange={(e) => setNewAmount(e.target.value)}
                />
              )}
              <CustomSelect
                options={UNIT_OPTIONS}
                value={newUnit}
                onChange={(val) => setNewUnit(val)}
              />
            </div>
          </div>

          <CustomCheckbox
            label="HWID Lock"
            description={
              canManageHwidLock
                ? "Bind the key to the first device that logs in. Turn off to allow any device."
                : "Only the owner or a permitted reseller can change this."
            }
            checked={newHwidLock}
            onChange={(val) => canManageHwidLock && setNewHwidLock(val)}
          />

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
              Create Key
            </button>
          </div>
        </form>
      </CustomModal>

      <CustomModal
        isOpen={editModalOpen}
        onClose={() => setEditModalOpen(false)}
        title="Edit License"
      >
        {selectedKey && (
          <div style={{ display: "flex", flexDirection: "column", gap: "14px" }}>
            <div style={{ fontSize: "12px", color: "#666666" }}>
              Key: <span style={{ fontFamily: "var(--font-mono)", color: "#ffffff" }}>{selectedKey.licesne_key}</span>
            </div>

            <CustomInput
              label="Nickname"
              value={editNickname}
              onChange={(e) => setEditNickname(e.target.value)}
            />

            <div style={{ display: "flex", flexDirection: "column", gap: "6px", borderTop: "1px solid #222222", paddingTop: "12px" }}>
              <label style={{ fontSize: "12px", fontWeight: 500, color: "#aaaaaa" }}>
                Add Extra Time
              </label>
              <div style={{ display: "grid", gridTemplateColumns: editUnit === "lifetime" ? "1fr" : "1fr 1fr", gap: "10px" }}>
                {editUnit !== "lifetime" && (
                  <CustomInput
                    placeholder="Amount (e.g. 1)"
                    type="number"
                    value={editAmount}
                    onChange={(e) => setEditAmount(e.target.value)}
                  />
                )}
                <CustomSelect
                  options={UNIT_OPTIONS}
                  value={editUnit}
                  onChange={(val) => setEditUnit(val)}
                />
              </div>
            </div>

            <div style={{ borderTop: "1px solid #222222", paddingTop: "12px" }}>
              <CustomCheckbox
                label="HWID Lock"
                description="Turn off to let this key run on any device."
                checked={editHwidLock}
                onChange={(val) => canManageHwidLock && setEditHwidLock(val)}
              />
            </div>

            <div style={{ display: "flex", justifyContent: "flex-end", gap: "8px", marginTop: "12px" }}>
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
    </div>
  );
};

const actionBtnStyle: React.CSSProperties = {
  backgroundColor: "#181818",
  border: "1px solid #282828",
  color: "#aaaaaa",
  borderRadius: "3px",
  width: "28px",
  height: "28px",
  display: "flex",
  alignItems: "center",
  justifyContent: "center",
  cursor: "pointer",
  transition: "all 0.1s ease",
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
