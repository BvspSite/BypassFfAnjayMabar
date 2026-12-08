import React from "react";

interface InputProps extends React.InputHTMLAttributes<HTMLInputElement> {
  label?: string;
  error?: string;
}

export const CustomInput: React.FC<InputProps> = ({ label, error, style, ...props }) => {
  return (
    <div style={{ display: "flex", flexDirection: "column", gap: "6px", width: "100%" }}>
      {label && (
        <label style={{ fontSize: "12px", fontWeight: 500, color: "#888888" }}>
          {label}
        </label>
      )}
      <input
        {...props}
        style={{
          width: "100%",
          height: "38px",
          backgroundColor: "#111111",
          border: error ? "1px solid #aa3333" : "1px solid #282828",
          borderRadius: "4px",
          color: "#ffffff",
          fontSize: "13px",
          padding: "0 12px",
          outline: "none",
          transition: "border-color 0.15s ease",
          ...style,
        }}
        onFocus={(e) => {
          e.currentTarget.style.borderColor = "#666666";
          props.onFocus?.(e);
        }}
        onBlur={(e) => {
          e.currentTarget.style.borderColor = error ? "#aa3333" : "#282828";
          props.onBlur?.(e);
        }}
      />
      {error && <span style={{ fontSize: "11px", color: "#cc4444" }}>{error}</span>}
    </div>
  );
};

