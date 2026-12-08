import React, { useState, useEffect } from "react";
import { api } from "./api";
import type { UserSession } from "./api";
import { CustomInput } from "./components/CustomInput";
import { DashboardTab } from "./tabs/DashboardTab";
import { LicensesTab } from "./tabs/LicensesTab";
import { ResellersTab } from "./tabs/ResellersTab";
import { VersionControlTab } from "./tabs/VersionControlTab";
import { BannedTab } from "./tabs/BannedTab";
import { LayoutDashboard, Key, Users, GitBranch, LogOut, ShieldAlert } from "lucide-react";

type RoutePath = "/login" | "/dashboard" | "/reseller";

const readRoute = (): RoutePath => {
  const path = window.location.pathname.replace(/\/+$/, "").toLowerCase();
  if (path === "/dashboard") return "/dashboard";
  if (path === "/reseller") return "/reseller";
  return "/login";
};

const homeFor = (role: "admin" | "reseller"): RoutePath => (role === "admin" ? "/dashboard" : "/reseller");

export function App() {
  const [user, setUser] = useState<UserSession | null>(null);
  const [route, setRoute] = useState<RoutePath>(readRoute);
  const [activeTab, setActiveTab] = useState<"dashboard" | "licenses" | "resellers" | "versions" | "bans">("dashboard");

  const [email, setEmail] = useState("");
  const [password, setPassword] = useState("");
  const [loginLoading, setLoginLoading] = useState(false);
  const [loginError, setLoginError] = useState("");

  const navigate = (path: RoutePath, replace: boolean = false) => {
    if (window.location.pathname !== path) {
      if (replace) {
        window.history.replaceState(null, "", path);
      } else {
        window.history.pushState(null, "", path);
      }
    }
    setRoute(path);
  };

  useEffect(() => {
    const onPopState = () => setRoute(readRoute());
    window.addEventListener("popstate", onPopState);
    return () => window.removeEventListener("popstate", onPopState);
  }, []);

  useEffect(() => {
    const savedToken = localStorage.getItem("tenzo_web_token");
    const savedUser = localStorage.getItem("tenzo_web_user");
    if (savedToken && savedUser) {
      try {
        setUser(JSON.parse(savedUser));
      } catch (e) {
        localStorage.removeItem("tenzo_web_token");
        localStorage.removeItem("tenzo_web_user");
      }
    }
  }, []);

  useEffect(() => {
    if (!user) {
      if (route !== "/login") navigate("/login", true);
      return;
    }
    const home = homeFor(user.role);
    if (route !== home) navigate(home, true);
  }, [user, route]);

  const handleLogin = async (e: React.FormEvent) => {
    e.preventDefault();
    setLoginError("");

    try {
      setLoginLoading(true);
      const session = await api.login(email, password);
      setUser(session);
      localStorage.setItem("tenzo_web_user", JSON.stringify(session));
      setActiveTab("dashboard");
      navigate(homeFor(session.role));
    } catch (err: any) {
      setLoginError(err.message || "Invalid credentials.");
    } finally {
      setLoginLoading(false);
    }
  };

  const handleLogout = async () => {
    try {
      await api.logout();
    } catch (_) {}
    setUser(null);
    navigate("/login", true);
  };

  if (!user) {
    return (
      <div
        style={{
          minHeight: "100vh",
          display: "flex",
          alignItems: "center",
          justifyContent: "center",
          backgroundColor: "#080808",
          padding: "20px",
        }}
      >
        <div
          className="animate-modal"
          style={{
            width: "360px",
            backgroundColor: "#111111",
            border: "1px solid #222222",
            borderRadius: "6px",
            padding: "28px",
            display: "flex",
            flexDirection: "column",
            gap: "20px",
            boxShadow: "0 16px 40px rgba(0, 0, 0, 0.7)",
          }}
        >
          <div style={{ display: "flex", flexDirection: "column", gap: "6px", alignItems: "center", textAlign: "center" }}>
            <img
              src="/logo.png"
              alt="Hybrid Logo"
              style={{ width: "42px", height: "42px", objectFit: "contain", marginBottom: "4px" }}
            />
            <h1 style={{ fontSize: "16px", fontWeight: 700, color: "#ffffff", letterSpacing: "-0.3px" }}>
              Hybrid bypass - reseller
            </h1>
            <p style={{ fontSize: "12px", color: "#666666" }}>
              Sign in to manage licenses and keys
            </p>
          </div>

          <form onSubmit={handleLogin} autoComplete="off" style={{ display: "flex", flexDirection: "column", gap: "14px" }}>
            <CustomInput
              label="Email"
              type="email"
              autoComplete="off"
              placeholder="admin@tenzo.io or reseller email"
              value={email}
              onChange={(e) => setEmail(e.target.value)}
            />

            <CustomInput
              label="Password"
              type="password"
              autoComplete="new-password"
              placeholder="••••••••••••"
              value={password}
              onChange={(e) => setPassword(e.target.value)}
            />

            {loginError && (
              <div
                style={{
                  fontSize: "12px",
                  color: "#dd5555",
                  backgroundColor: "#1c1111",
                  border: "1px solid #331818",
                  padding: "8px 12px",
                  borderRadius: "4px",
                }}
              >
                {loginError}
              </div>
            )}

            <button
              type="submit"
              disabled={loginLoading}
              style={{
                backgroundColor: "#ffffff",
                color: "#000000",
                border: "none",
                borderRadius: "4px",
                height: "38px",
                fontSize: "13px",
                fontWeight: 600,
                cursor: loginLoading ? "default" : "pointer",
                opacity: loginLoading ? 0.7 : 1,
                marginTop: "6px",
                transition: "opacity 0.12s ease",
              }}
            >
              {loginLoading ? "Authenticating..." : "Sign In"}
            </button>
          </form>

          <div style={{ borderTop: "1px solid #1a1a1a", paddingTop: "14px", textAlign: "center" }}>
            <span style={{ fontSize: "11px", color: "#555555" }}>
              Owner: <span style={{ color: "#888888" }}>admin@tenzo.io</span>
            </span>
          </div>
        </div>
      </div>
    );
  }

  return (
    <div style={{ minHeight: "100vh", display: "flex", flexDirection: "column", backgroundColor: "#080808" }}>
      <header
        style={{
          height: "56px",
          backgroundColor: "#0d0d0d",
          borderBottom: "1px solid #1c1c1c",
          display: "flex",
          alignItems: "center",
          justifyContent: "space-between",
          padding: "0 28px",
          position: "sticky",
          top: 0,
          zIndex: 50,
        }}
      >
        <div style={{ display: "flex", alignItems: "center", gap: "28px" }}>
          <div style={{ display: "flex", alignItems: "center", gap: "10px" }}>
            <img
              src="/logo.png"
              alt="Logo"
              style={{ width: "24px", height: "24px", objectFit: "contain" }}
            />
            <span style={{ fontSize: "14px", fontWeight: 700, color: "#ffffff", letterSpacing: "-0.3px" }}>
              Hybrid bypass - reseller
            </span>
          </div>

          <nav style={{ display: "flex", alignItems: "center", gap: "6px" }}>
            <NavTab
              label="Dashboard"
              icon={<LayoutDashboard size={14} />}
              active={activeTab === "dashboard"}
              onClick={() => setActiveTab("dashboard")}
            />
            <NavTab
              label="Licenses"
              icon={<Key size={14} />}
              active={activeTab === "licenses"}
              onClick={() => setActiveTab("licenses")}
            />
            {user.role === "admin" && (
              <NavTab
                label="Resellers"
                icon={<Users size={14} />}
                active={activeTab === "resellers"}
                onClick={() => setActiveTab("resellers")}
              />
            )}
            {user.role === "admin" && (
              <NavTab
                label="Version Control"
                icon={<GitBranch size={14} />}
                active={activeTab === "versions"}
                onClick={() => setActiveTab("versions")}
              />
            )}
            {user.role === "admin" && (
              <NavTab
                label="Bans"
                icon={<ShieldAlert size={14} />}
                active={activeTab === "bans"}
                onClick={() => setActiveTab("bans")}
              />
            )}
          </nav>
        </div>

        <div style={{ display: "flex", alignItems: "center", gap: "16px" }}>
          <div style={{ display: "flex", flexDirection: "column", alignItems: "flex-end" }}>
            <span style={{ fontSize: "12px", fontWeight: 600, color: "#ffffff" }}>
              {user.role === "admin" ? "Owner" : user.name}
            </span>
            <span style={{ fontSize: "11px", color: "#666666" }}>
              {user.role === "admin" ? "admin" : `Reseller (${user.is_unlimited ? "Unlimited" : `${user.balance_keys} keys left`})`}
            </span>
          </div>

          <button
            onClick={handleLogout}
            title="Log Out"
            style={{
              backgroundColor: "#161616",
              border: "1px solid #282828",
              color: "#888888",
              borderRadius: "4px",
              padding: "6px 10px",
              display: "flex",
              alignItems: "center",
              gap: "6px",
              fontSize: "12px",
              cursor: "pointer",
              transition: "all 0.12s ease",
            }}
            onMouseEnter={(e) => {
              e.currentTarget.style.color = "#ffffff";
              e.currentTarget.style.borderColor = "#444444";
            }}
            onMouseLeave={(e) => {
              e.currentTarget.style.color = "#888888";
              e.currentTarget.style.borderColor = "#282828";
            }}
          >
            <LogOut size={13} />
            <span>Sign Out</span>
          </button>
        </div>
      </header>

      <main style={{ flex: 1, padding: "28px", maxWidth: "1280px", width: "100%", margin: "0 auto" }}>
        {activeTab === "dashboard" && <DashboardTab user={user} />}
        {activeTab === "licenses" && <LicensesTab user={user} />}
        {activeTab === "resellers" && user.role === "admin" && <ResellersTab user={user} />}
        {activeTab === "versions" && user.role === "admin" && <VersionControlTab user={user} />}
        {activeTab === "bans" && user.role === "admin" && <BannedTab user={user} />}
      </main>
    </div>
  );
}

const NavTab: React.FC<{
  label: string;
  icon: React.ReactNode;
  active: boolean;
  onClick: () => void;
}> = ({ label, icon, active, onClick }) => {
  return (
    <button
      onClick={onClick}
      style={{
        display: "flex",
        alignItems: "center",
        gap: "6px",
        backgroundColor: active ? "#1c1c1c" : "transparent",
        color: active ? "#ffffff" : "#777777",
        border: active ? "1px solid #2e2e2e" : "1px solid transparent",
        borderRadius: "4px",
        padding: "6px 12px",
        fontSize: "13px",
        fontWeight: active ? 500 : 400,
        cursor: "pointer",
        transition: "all 0.1s ease",
      }}
      onMouseEnter={(e) => {
        if (!active) {
          e.currentTarget.style.color = "#cccccc";
          e.currentTarget.style.backgroundColor = "#121212";
        }
      }}
      onMouseLeave={(e) => {
        if (!active) {
          e.currentTarget.style.color = "#777777";
          e.currentTarget.style.backgroundColor = "transparent";
        }
      }}
    >
      {icon}
      <span>{label}</span>
    </button>
  );
};

export default App;
