import React, { useState, useRef, useEffect } from "react";
import { ChevronDown } from "lucide-react";

export interface OptionItem {
  value: string;
  label: string;
}

interface SelectProps {
  label?: string;
  options: OptionItem[];
  value: string;
  onChange: (val: string) => void;
  width?: string;
}

export const CustomSelect: React.FC<SelectProps> = ({
  label,
  options,
  value,
  onChange,
  width = "100%",
}) => {
  const [open, setOpen] = useState(false);
  const containerRef = useRef<HTMLDivElement>(null);

  const selectedOption = options.find((o) => o.value === value) || options[0];

  useEffect(() => {
    const handleOutside = (e: MouseEvent) => {
      if (containerRef.current && !containerRef.current.contains(e.target as Node)) {
        setOpen(false);
      }
    };
    document.addEventListener("mousedown", handleOutside);
    return () => document.removeEventListener("mousedown", handleOutside);
  }, []);

  return (
    <div ref={containerRef} style={{ display: "flex", flexDirection: "column", gap: "6px", width }}>
      {label && (
        <label style={{ fontSize: "12px", fontWeight: 500, color: "#888888" }}>
          {label}
        </label>
      )}
      <div style={{ position: "relative" }}>
        <button
          type="button"
          onClick={() => setOpen(!open)}
          style={{
            width: "100%",
            height: "38px",
            backgroundColor: "#111111",
            border: open ? "1px solid #666666" : "1px solid #282828",
            borderRadius: "4px",
            color: "#ffffff",
            fontSize: "13px",
            padding: "0 12px",
            display: "flex",
            alignItems: "center",
            justifyContent: "space-between",
            cursor: "pointer",
            outline: "none",
            transition: "border-color 0.15s ease",
          }}
        >
          <span>{selectedOption ? selectedOption.label : "Select..."}</span>
          <ChevronDown
            size={15}
            color="#777777"
            style={{
              transform: open ? "rotate(180deg)" : "rotate(0deg)",
              transition: "transform 0.15s ease",
            }}
          />
        </button>

        {open && (
          <div
            style={{
              position: "absolute",
              top: "calc(100% + 4px)",
              left: 0,
              width: "100%",
              backgroundColor: "#141414",
              border: "1px solid #333333",
              borderRadius: "4px",
              boxShadow: "0 8px 24px rgba(0, 0, 0, 0.6)",
              zIndex: 100,
              maxHeight: "220px",
              overflowY: "auto",
              padding: "4px",
            }}
          >
            {options.map((opt) => {
              const isSelected = opt.value === value;
              return (
                <div
                  key={opt.value}
                  onClick={() => {
                    onChange(opt.value);
                    setOpen(false);
                  }}
                  style={{
                    padding: "8px 12px",
                    fontSize: "13px",
                    color: isSelected ? "#ffffff" : "#aaaaaa",
                    backgroundColor: isSelected ? "#222222" : "transparent",
                    borderRadius: "3px",
                    cursor: "pointer",
                    display: "flex",
                    alignItems: "center",
                    justifyContent: "space-between",
                    transition: "background-color 0.1s ease",
                  }}
                  onMouseEnter={(e) => {
                    if (!isSelected) e.currentTarget.style.backgroundColor = "#1a1a1a";
                  }}
                  onMouseLeave={(e) => {
                    if (!isSelected) e.currentTarget.style.backgroundColor = "transparent";
                  }}
                >
                  <span>{opt.label}</span>
                </div>
              );
            })}
          </div>
        )}
      </div>
    </div>
  );
};

