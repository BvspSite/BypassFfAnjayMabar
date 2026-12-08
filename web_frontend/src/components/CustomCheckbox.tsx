import React from "react";
import { Check } from "lucide-react";

interface CheckboxProps {
  label: string;
  checked: boolean;
  onChange: (val: boolean) => void;
  description?: string;
}

export const CustomCheckbox: React.FC<CheckboxProps> = ({
  label,
  checked,
  onChange,
  description,
}) => {
  return (
    <div
      onClick={() => onChange(!checked)}
      style={{
        display: "flex",
        alignItems: "flex-start",
        gap: "10px",
        cursor: "pointer",
        userSelect: "none",
        padding: "4px 0",
      }}
    >
      <div
        style={{
          width: "18px",
          height: "18px",
          marginTop: "1px",
          borderRadius: "3px",
          border: checked ? "1px solid #ffffff" : "1px solid #3a3a3a",
          backgroundColor: checked ? "#ffffff" : "#111111",
          display: "flex",
          alignItems: "center",
          justifyContent: "center",
          transition: "all 0.12s ease",
          flexShrink: 0,
        }}
      >
        {checked && <Check size={13} color="#000000" strokeWidth={3} />}
      </div>
      <div style={{ display: "flex", flexDirection: "column" }}>
        <span style={{ fontSize: "13px", fontWeight: 500, color: checked ? "#ffffff" : "#aaaaaa" }}>
          {label}
        </span>
        {description && (
          <span style={{ fontSize: "11px", color: "#666666", marginTop: "2px" }}>
            {description}
          </span>
        )}
      </div>
    </div>
  );
};

