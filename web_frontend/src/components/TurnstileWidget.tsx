import React, { useState } from "react";
import { Check, Loader2 } from "lucide-react";

interface TurnstileProps {
  onVerify: (token: string) => void;
  isVerified: boolean;
}

export const TurnstileWidget: React.FC<TurnstileProps> = ({ onVerify, isVerified }) => {
  const [loading, setLoading] = useState(false);

  const handleClick = () => {
    if (isVerified || loading) return;
    setLoading(true);
    setTimeout(() => {
      setLoading(false);
      onVerify("cf_turnstile_tok_" + Math.random().toString(36).substring(2));
    }, 900);
  };

  return (
    <div
      onClick={handleClick}
      style={{
        display: "inline-flex",
        alignItems: "center",
        justifyContent: "space-between",
        width: "300px",
        height: "64px",
        backgroundColor: "#111111",
        border: "1px solid #282828",
        borderRadius: "4px",
        padding: "0 16px",
        cursor: isVerified ? "default" : "pointer",
        userSelect: "none",
        transition: "border-color 0.15s ease",
      }}
      onMouseEnter={(e) => {
        if (!isVerified) e.currentTarget.style.borderColor = "#444444";
      }}
      onMouseLeave={(e) => {
        if (!isVerified) e.currentTarget.style.borderColor = "#282828";
      }}
    >
      <div style={{ display: "flex", alignItems: "center", gap: "12px" }}>
        <div
          style={{
            width: "24px",
            height: "24px",
            borderRadius: "3px",
            border: isVerified ? "none" : "2px solid #555555",
            backgroundColor: isVerified ? "#ffffff" : "transparent",
            display: "flex",
            alignItems: "center",
            justifyContent: "center",
            transition: "all 0.15s ease",
          }}
        >
          {loading && <Loader2 size={16} color="#ffffff" className="animate-spin" />}
          {isVerified && <Check size={16} color="#000000" strokeWidth={3} />}
        </div>
        <span style={{ fontSize: "13px", color: isVerified ? "#cccccc" : "#888888", fontWeight: 500 }}>
          {isVerified ? "Success" : loading ? "Verifying..." : "Verify you are human"}
        </span>
      </div>

      <div style={{ display: "flex", flexDirection: "column", alignItems: "flex-end" }}>
        <div style={{ display: "flex", alignItems: "center", gap: "4px" }}>
          <svg width="18" height="18" viewBox="0 0 24 24" fill="none">
            <path
              d="M17.5 19H7.5C4.46 19 2 16.54 2 13.5C2 10.64 4.19 8.29 7 8.04C7.79 5.14 10.41 3 13.5 3C17.09 3 20 5.91 20 9.5C21.72 10.19 23 11.85 23 13.8C23 16.67 20.67 19 17.5 19Z"
              fill="#555555"
            />
          </svg>
          <span style={{ fontSize: "11px", fontWeight: 600, color: "#777777", letterSpacing: "0.5px" }}>
            Cloudflare
          </span>
        </div>
        <span style={{ fontSize: "9px", color: "#444444" }}>Privacy • Terms</span>
      </div>
    </div>
  );
};

