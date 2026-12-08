import React, { useEffect, useState } from "react";
import { api } from "../api";
import type { SystemStats, UserSession } from "../api";
import { Users, Key, ShieldAlert, Cpu, RefreshCw, GitBranch, Copy, Check, Terminal, Image } from "lucide-react";

interface Props {
  user: UserSession;
}

export const DashboardTab: React.FC<Props> = ({ user }) => {
  const [stats, setStats] = useState<SystemStats | null>(null);
  const [loading, setLoading] = useState(true);
  const [copiedSecret, setCopiedSecret] = useState(false);
  const [bannerUrl, setBannerUrl] = useState("");
  const [bannerLink, setBannerLink] = useState("https://www.youtube.com/@TenzoXCODE");
  const [savingBanner, setSavingBanner] = useState(false);
  const [bannerSaved, setBannerSaved] = useState(false);

  const [resellerVersion, setResellerVersion] = useState("1.0");
  const [savingVersion, setSavingVersion] = useState(false);
  const [versionSaved, setVersionSaved] = useState(false);

  const loadStats = async () => {
    try {
      setLoading(true);
      const data = await api.getStats();
      setStats(data);
      if (data?.client_version) {
        setResellerVersion(data.client_version);
      } else if (user.client_version) {
        setResellerVersion(user.client_version);
      }
      const b = await api.getBanner();
      if (b) {
        if (b.banner_url) setBannerUrl(b.banner_url);
        if (b.banner_link) setBannerLink(b.banner_link);
      }
    } catch (e) {
      console.error(e);
    } finally {
      setLoading(false);
    }
  };

  useEffect(() => {
    loadStats();
  }, []);

  const handleCopySecret = () => {
    const sec = stats?.secret_key || user.secret_key || "";
    if (!sec) return;
    navigator.clipboard.writeText(sec);
    setCopiedSecret(true);
    setTimeout(() => setCopiedSecret(false), 1500);
  };

  const handleSaveVersion = async () => {
    try {
      setSavingVersion(true);
      const res = await api.setResellerVersion(resellerVersion.trim());
      if (res?.client_version) setResellerVersion(res.client_version);
      setVersionSaved(true);
      setTimeout(() => setVersionSaved(false), 2000);
      loadStats();
    } catch (e: any) {
      alert(e.message || "Failed to update version");
    } finally {
      setSavingVersion(false);
    }
  };

  const handleSaveBanner = async () => {
    try {
      setSavingBanner(true);
      const ok = await api.updateBanner(bannerUrl.trim(), bannerLink.trim());
      if (ok) {
        setBannerSaved(true);
        setTimeout(() => setBannerSaved(false), 2000);
      }
    } catch (e) {
      console.error(e);
    } finally {
      setSavingBanner(false);
    }
  };

  return (
    <div className="animate-fade-in" style={{ display: "flex", flexDirection: "column", gap: "24px" }}>
      <div style={{ display: "flex", alignItems: "center", justifyContent: "space-between" }}>
        <div>
          <h2 style={{ fontSize: "18px", fontWeight: 600, color: "#ffffff" }}>
            Overview
          </h2>
        </div>
        <button
          onClick={loadStats}
          style={{
            display: "flex",
            alignItems: "center",
            gap: "6px",
            backgroundColor: "#111111",
            border: "1px solid #282828",
            color: "#aaaaaa",
            borderRadius: "4px",
            padding: "6px 12px",
            fontSize: "12px",
            cursor: "pointer",
            transition: "all 0.12s ease",
          }}
          onMouseEnter={(e) => {
            e.currentTarget.style.borderColor = "#444444";
            e.currentTarget.style.color = "#ffffff";
          }}
          onMouseLeave={(e) => {
            e.currentTarget.style.borderColor = "#282828";
            e.currentTarget.style.color = "#aaaaaa";
          }}
        >
          <RefreshCw size={13} className={loading ? "animate-spin" : ""} />
          <span>Refresh</span>
        </button>
      </div>

      <div
        style={{
          display: "grid",
          gridTemplateColumns: "repeat(auto-fit, minmax(200px, 1fr))",
          gap: "14px",
        }}
      >
        <StatCard
          label="Active Licenses"
          value={stats ? stats.active_licenses : "0"}
          icon={<Key size={16} />}
        />
        <StatCard
          label="Total Licenses"
          value={stats ? stats.total_licenses : "0"}
          icon={<Users size={16} />}
        />
        <StatCard
          label="Online Sessions"
          value={stats ? stats.online_sessions : "0"}
          icon={<Cpu size={16} />}
        />
        <StatCard
          label="Banned Keys"
          value={stats ? stats.banned_licenses : "0"}
          icon={<ShieldAlert size={16} />}
        />
        {user.role === "admin" && (
          <StatCard
            label="Active Resellers"
            value={stats ? stats.total_resellers : "0"}
            icon={<Users size={16} />}
          />
        )}
        <StatCard
          label="Client Version"
          value={stats ? stats.client_version : "1.0"}
          icon={<GitBranch size={16} />}
        />
        {user.role === "admin" && (
          <StatCard
            label="DLL Release"
            value={stats ? stats.dll_version : "n/a"}
            icon={<Terminal size={16} />}
          />
        )}
      </div>

      <div
        style={{
          backgroundColor: "#111111",
          border: "1px solid #222222",
          borderRadius: "6px",
          padding: "20px",
          display: "flex",
          flexDirection: "column",
          gap: "14px",
        }}
      >
        <h3 style={{ fontSize: "14px", fontWeight: 600, color: "#ffffff" }}>
          Account Details
        </h3>
        <div style={{ display: "grid", gridTemplateColumns: "1fr 1fr", gap: "16px", fontSize: "13px" }}>
          <div>
            <span style={{ color: "#666666" }}>Email:</span>
            <span style={{ color: "#dddddd", marginLeft: "8px", fontWeight: 500 }}>{user.email}</span>
          </div>
          <div>
            <span style={{ color: "#666666" }}>Role:</span>
            <span style={{ color: "#dddddd", marginLeft: "8px", fontWeight: 500 }}>
              {user.role === "admin" ? "Owner" : "Reseller"}
            </span>
          </div>
          <div style={{ gridColumn: "1 / -1", display: "flex", alignItems: "center", gap: "10px" }}>
            <span style={{ color: "#666666" }}>Secret:</span>
            <span
              className="secret-blur"
              title="Hover to reveal secret"
              style={{
                fontFamily: "var(--font-mono)",
                fontSize: "12px",
                color: "#dddddd",
                backgroundColor: "#181818",
                padding: "3px 8px",
                borderRadius: "3px",
                border: "1px solid #282828",
              }}
            >
              {stats?.secret_key || user.secret_key || ""}
            </span>
            <button
              onClick={handleCopySecret}
              style={{
                background: "none",
                border: "none",
                color: copiedSecret ? "#ffffff" : "#666666",
                cursor: "pointer",
                padding: "2px",
                display: "inline-flex",
                alignItems: "center",
              }}
              title="Copy Secret"
            >
              {copiedSecret ? <Check size={14} /> : <Copy size={14} />}
            </button>
          </div>
          {user.role === "reseller" && (
            <>
              <div>
                <span style={{ color: "#666666" }}>Key Balance:</span>
                <span style={{ color: "#dddddd", marginLeft: "8px", fontWeight: 500 }}>
                  {user.is_unlimited ? "Unlimited" : user.balance_keys}
                </span>
              </div>
              <div>
                <span style={{ color: "#666666" }}>HWID Reset Allowed:</span>
                <span style={{ color: "#dddddd", marginLeft: "8px", fontWeight: 500 }}>
                  {user.can_reset_hwid ? "Yes" : "No"}
                </span>
              </div>
            </>
          )}
        </div>
      </div>

      <div
        style={{
          backgroundColor: "#111111",
          border: "1px solid #222222",
          borderRadius: "6px",
          padding: "20px",
          display: "flex",
          flexDirection: "column",
          gap: "14px",
        }}
      >
        <div style={{ display: "flex", alignItems: "center", justifyContent: "space-between" }}>
          <div style={{ display: "flex", alignItems: "center", gap: "8px" }}>
            <GitBranch size={16} color="#888888" />
            <h3 style={{ fontSize: "14px", fontWeight: 600, color: "#ffffff" }}>
              {user.role === "admin" ? "My Loader Version" : "My Loader Version Control"}
            </h3>
          </div>
          {versionSaved && (
            <span style={{ fontSize: "12px", color: "#10b981", display: "flex", alignItems: "center", gap: "4px" }}>
              <Check size={13} /> Saved (v{resellerVersion})
            </span>
          )}
        </div>
        <p style={{ fontSize: "12px", color: "#888888", margin: 0, lineHeight: 1.5 }}>
          {user.role === "admin"
            ? "This is the version your own loader reports on login. Your keys, and keys without a reseller, must match it exactly, so an old build stops at the update-required screen."
            : "This is the version your loader reports on login. Set it in your build with bypass.version(\"1.1\"). Only your own loader is checked, so bumping it never affects other resellers or the owner."}
        </p>
        <div style={{ display: "flex", alignItems: "center", gap: "12px" }}>
          <div style={{ flex: 1, maxWidth: "240px" }}>
            <label style={{ fontSize: "11px", color: "#666666", display: "block", marginBottom: "4px" }}>
              {user.role === "admin" ? "Required Client Version:" : "Active Client Version:"}
            </label>
            <input
              type="text"
              placeholder="e.g. 1.0"
              value={resellerVersion}
              onChange={(e) => setResellerVersion(e.target.value)}
              style={{
                width: "100%",
                boxSizing: "border-box",
                backgroundColor: "#0d0d0d",
                border: "1px solid #282828",
                borderRadius: "4px",
                padding: "8px 12px",
                fontSize: "13px",
                color: "#ffffff",
                outline: "none",
                fontFamily: "var(--font-mono)",
              }}
            />
          </div>
          <div style={{ alignSelf: "flex-end" }}>
            <button
              onClick={handleSaveVersion}
              disabled={savingVersion || !resellerVersion.trim()}
              style={{
                backgroundColor: "#2563eb",
                border: "none",
                color: "#ffffff",
                borderRadius: "4px",
                padding: "8px 20px",
                fontSize: "12px",
                fontWeight: 500,
                cursor: savingVersion ? "default" : "pointer",
              }}
            >
              {savingVersion ? "Saving..." : "Save Version"}
            </button>
          </div>
        </div>
      </div>

      <div
        style={{
          backgroundColor: "#111111",
          border: "1px solid #222222",
          borderRadius: "6px",
          padding: "20px",
          display: "flex",
          flexDirection: "column",
          gap: "14px",
        }}
      >
        <div style={{ display: "flex", alignItems: "center", justifyContent: "space-between" }}>
          <div style={{ display: "flex", alignItems: "center", gap: "8px" }}>
            <Image size={15} color="#888888" />
            <h3 style={{ fontSize: "14px", fontWeight: 600, color: "#ffffff" }}>
              In-Lobby Splash Banner
            </h3>
          </div>
          {bannerSaved && (
            <span style={{ fontSize: "12px", color: "#10b981", display: "flex", alignItems: "center", gap: "4px" }}>
              <Check size={13} /> Saved successfully
            </span>
          )}
        </div>
        <p style={{ fontSize: "12px", color: "#888888", margin: 0 }}>
          Customize the game lobby event popup image and redirect link (YouTube/Discord) for your clients.
        </p>
        <div style={{ display: "flex", flexDirection: "column", gap: "10px" }}>
          <div>
            <label style={{ fontSize: "11px", color: "#666666", display: "block", marginBottom: "4px" }}>
              Splash Image URL (JPG/PNG):
            </label>
            <input
              type="text"
              value={bannerUrl}
              onChange={(e) => setBannerUrl(e.target.value)}
              placeholder="https://i.ibb.co/Q7bt3qFz/3039d76b-1abc-4c92-b9f5-8ffe1846ed60.jpg"
              style={{
                width: "100%",
                boxSizing: "border-box",
                backgroundColor: "#0d0d0d",
                border: "1px solid #282828",
                borderRadius: "4px",
                padding: "8px 12px",
                fontSize: "13px",
                color: "#ffffff",
                outline: "none",
              }}
            />
          </div>
          <div>
            <label style={{ fontSize: "11px", color: "#666666", display: "block", marginBottom: "4px" }}>
              Splash Redirect URL (Discord / YouTube link):
            </label>
            <input
              type="text"
              value={bannerLink}
              onChange={(e) => setBannerLink(e.target.value)}
              placeholder="https://www.youtube.com/@TenzoXCODE"
              style={{
                width: "100%",
                boxSizing: "border-box",
                backgroundColor: "#0d0d0d",
                border: "1px solid #282828",
                borderRadius: "4px",
                padding: "8px 12px",
                fontSize: "13px",
                color: "#ffffff",
                outline: "none",
              }}
            />
          </div>
          <div style={{ display: "flex", justifyContent: "flex-end", marginTop: "4px" }}>
            <button
              onClick={handleSaveBanner}
              disabled={savingBanner}
              style={{
                backgroundColor: "#2563eb",
                border: "none",
                color: "#ffffff",
                borderRadius: "4px",
                padding: "8px 20px",
                fontSize: "12px",
                fontWeight: 500,
                cursor: "pointer",
              }}
            >
              {savingBanner ? "Saving..." : "Save Banner & Link"}
            </button>
          </div>
        </div>
        {bannerUrl && (
          <div style={{ marginTop: "6px" }}>
            <span style={{ fontSize: "11px", color: "#666666", display: "block", marginBottom: "6px" }}>Live Preview:</span>
            <img
              src={bannerUrl}
              alt="Splash Banner Preview"
              style={{ maxHeight: "120px", borderRadius: "4px", border: "1px solid #282828", objectFit: "contain" }}
              onError={(e) => { (e.target as HTMLElement).style.display = "none"; }}
            />
          </div>
        )}
      </div>

      <div
        style={{
          backgroundColor: "#111111",
          border: "1px solid #222222",
          borderRadius: "6px",
          padding: "20px",
          display: "flex",
          flexDirection: "column",
          gap: "12px",
        }}
      >
        <div style={{ display: "flex", alignItems: "center", gap: "8px" }}>
          <Terminal size={15} color="#888888" />
          <h3 style={{ fontSize: "14px", fontWeight: 600, color: "#ffffff" }}>
            Credits
          </h3>
        </div>
        <div style={{ display: "flex", flexDirection: "column", gap: "8px", fontSize: "13px" }}>
          <div style={{ backgroundColor: "#0d0d0d", padding: "10px 14px", borderRadius: "4px", border: "1px solid #1c1c1c" }}>
            <span style={{ color: "#ffffff", fontWeight: 600 }}>dev1 : Tenzo</span>
            <span style={{ color: "#777777", marginLeft: "8px" }}>
              (I created this proj by combining all my past knowledge of emu detection of ff)
            </span>
          </div>
          <div style={{ backgroundColor: "#0d0d0d", padding: "10px 14px", borderRadius: "4px", border: "1px solid #1c1c1c" }}>
            <span style={{ color: "#ffffff", fontWeight: 600 }}>dev2 : 1nonlycipher</span>
            <span style={{ color: "#777777", marginLeft: "8px" }}>
              (helped a ton on research and stuff)
            </span>
          </div>
          <div style={{ backgroundColor: "#0d0d0d", padding: "10px 14px", borderRadius: "4px", border: "1px solid #1c1c1c" }}>
            <span style={{ color: "#ffffff", fontWeight: 600 }}>dev 3 : scorpion</span>
            <span style={{ color: "#777777", marginLeft: "8px" }}>
              (also helped a ton specially when i started 2-3 month ago on bypass i had 0 knowledge nearly he helped me gain tons of info since he has been working on bypass longer)
            </span>
          </div>
        </div>
      </div>
    </div>
  );
};

const StatCard: React.FC<{
  label: string;
  value: string | number;
  icon: React.ReactNode;
  subtext?: string;
}> = ({ label, value, icon, subtext }) => {
  return (
    <div
      style={{
        backgroundColor: "#111111",
        border: "1px solid #202020",
        borderRadius: "6px",
        padding: "16px",
        display: "flex",
        flexDirection: "column",
        gap: "8px",
        transition: "border-color 0.15s ease",
      }}
      onMouseEnter={(e) => (e.currentTarget.style.borderColor = "#333333")}
      onMouseLeave={(e) => (e.currentTarget.style.borderColor = "#202020")}
    >
      <div style={{ display: "flex", alignItems: "center", justifyContent: "space-between", color: "#666666" }}>
        <span style={{ fontSize: "12px", fontWeight: 500 }}>{label}</span>
        <div style={{ color: "#888888" }}>{icon}</div>
      </div>
      <div style={{ fontSize: "22px", fontWeight: 600, color: "#ffffff", letterSpacing: "-0.5px" }}>
        {value}
      </div>
      {subtext && (
        <span style={{ fontSize: "11px", color: "#555555", fontFamily: "var(--font-mono)" }}>
          {subtext}
        </span>
      )}
    </div>
  );
};
