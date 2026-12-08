import React, { useState, useEffect } from "react";
import { api } from "../api";
import type { VersionItem, UserSession } from "../api";
import { CustomInput } from "../components/CustomInput";
import { UploadCloud, CheckCircle2, FileCode, Clock, RotateCcw, Trash2, Check } from "lucide-react";

interface Props {
  user: UserSession;
}

export const VersionControlTab: React.FC<Props> = ({ user }) => {
  const [versions, setVersions] = useState<VersionItem[]>([]);
  const [loading, setLoading] = useState(false);

  const [uploadVersion, setUploadVersion] = useState("1.1.0");
  const [changelog, setChangelog] = useState("");
  const [selectedFile, setSelectedFile] = useState<File | null>(null);
  const [uploading, setUploading] = useState(false);
  const [uploadSuccess, setUploadSuccess] = useState<string | null>(null);
  const [uploadError, setUploadError] = useState<string | null>(null);
  const [actionLoadingId, setActionLoadingId] = useState<number | null>(null);
  const [actionNotice, setActionNotice] = useState<string | null>(null);

  const loadVersions = async () => {
    try {
      setLoading(true);
      const data = await api.getVersions();
      setVersions(data);
    } catch (e) {
      console.error(e);
    } finally {
      setLoading(false);
    }
  };

  useEffect(() => {
    loadVersions();
  }, []);

  const handleActivate = async (v: VersionItem) => {
    try {
      setActionLoadingId(v.id);
      setActionNotice(null);
      await api.activateVersion(v.id);
      setActionNotice(`Version v${v.version_str} is now the active release.`);
      await loadVersions();
    } catch (err: any) {
      alert(err.message || "Failed to switch version");
    } finally {
      setActionLoadingId(null);
    }
  };

  const handleDelete = async (v: VersionItem) => {
    if (!window.confirm(`Are you sure you want to delete release v${v.version_str}? This cannot be undone.`)) {
      return;
    }
    try {
      setActionLoadingId(v.id);
      setActionNotice(null);
      await api.deleteVersion(v.id);
      setActionNotice(`Release v${v.version_str} removed.`);
      await loadVersions();
    } catch (err: any) {
      alert(err.message || "Failed to delete release");
    } finally {
      setActionLoadingId(null);
    }
  };

  const handleUpload = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!selectedFile) {
      setUploadError("Please select a binary file (.dll) to upload.");
      return;
    }
    setUploading(true);
    setUploadError(null);
    setUploadSuccess(null);

    const formData = new FormData();
    formData.append("version_str", uploadVersion.trim());
    formData.append("changelog", changelog.trim());
    formData.append("file", selectedFile);

    try {
      const res = await api.uploadDllVersion(formData);
      setUploadSuccess(`Release ${uploadVersion} uploaded. SHA256: ${res.sha256.substring(0, 16)}...`);
      setSelectedFile(null);
      setChangelog("");
      loadVersions();
    } catch (err: any) {
      setUploadError(err.message || "Failed to deploy binary version.");
    } finally {
      setUploading(false);
    }
  };

  return (
    <div className="animate-fade-in" style={{ display: "flex", flexDirection: "column", gap: "24px" }}>
      <div>
        <h2 style={{ fontSize: "18px", fontWeight: 600, color: "#ffffff" }}>
          Version Control
        </h2>
      </div>

      {user.role === "admin" && (
        <div
          style={{
            backgroundColor: "#111111",
            border: "1px solid #202020",
            borderRadius: "6px",
            padding: "20px",
            display: "flex",
            flexDirection: "column",
            gap: "16px",
          }}
        >
          <div style={{ display: "flex", alignItems: "center", gap: "8px" }}>
            <UploadCloud size={18} color="#ffffff" />
            <h3 style={{ fontSize: "14px", fontWeight: 600, color: "#ffffff" }}>
              Upload Binary Release (DLL)
            </h3>
          </div>

          <form onSubmit={handleUpload} style={{ display: "flex", flexDirection: "column", gap: "14px" }}>
            <div style={{ display: "grid", gridTemplateColumns: "1fr 2fr", gap: "12px" }}>
              <CustomInput
                label="Version"
                placeholder="e.g. 1.1.0"
                value={uploadVersion}
                onChange={(e) => setUploadVersion(e.target.value)}
              />
              <CustomInput
                label="Changelog"
                placeholder="e.g. Memory optimizations, new pattern signatures"
                value={changelog}
                onChange={(e) => setChangelog(e.target.value)}
              />
            </div>

            <div
              style={{
                border: "1px dashed #333333",
                borderRadius: "4px",
                padding: "20px",
                textAlign: "center",
                backgroundColor: "#0d0d0d",
                cursor: "pointer",
              }}
              onClick={() => document.getElementById("dllFileInput")?.click()}
            >
              <FileCode size={24} color="#666666" style={{ margin: "0 auto 8px" }} />
              <div style={{ fontSize: "13px", color: "#cccccc" }}>
                {selectedFile ? (
                  <span style={{ color: "#ffffff", fontWeight: 500 }}>
                    {selectedFile.name} ({(selectedFile.size / 1024).toFixed(1)} KB)
                  </span>
                ) : (
                  <span>Click to select native binary (.dll)</span>
                )}
              </div>
              <input
                id="dllFileInput"
                type="file"
                accept=".dll,.exe,.bin"
                style={{ display: "none" }}
                onChange={(e) => {
                  if (e.target.files && e.target.files[0]) {
                    setSelectedFile(e.target.files[0]);
                  }
                }}
              />
            </div>

            {uploadSuccess && (
              <div style={{ display: "flex", alignItems: "center", gap: "8px", fontSize: "12px", color: "#66cc66", backgroundColor: "#0f1c0f", padding: "8px 12px", borderRadius: "4px" }}>
                <CheckCircle2 size={15} />
                <span>{uploadSuccess}</span>
              </div>
            )}

            {uploadError && (
              <div style={{ fontSize: "12px", color: "#dd5555", backgroundColor: "#1e1010", padding: "8px 12px", borderRadius: "4px" }}>
                {uploadError}
              </div>
            )}

            <div style={{ display: "flex", justifyContent: "flex-end" }}>
              <button
                type="submit"
                disabled={uploading}
                style={{
                  backgroundColor: "#ffffff",
                  color: "#000000",
                  border: "none",
                  borderRadius: "4px",
                  padding: "0 18px",
                  height: "36px",
                  fontSize: "13px",
                  fontWeight: 500,
                  cursor: uploading ? "default" : "pointer",
                  opacity: uploading ? 0.7 : 1,
                }}
              >
                {uploading ? "Deploying..." : "Upload Binary"}
              </button>
            </div>
          </form>
        </div>
      )}

      <div
        style={{
          backgroundColor: "#111111",
          border: "1px solid #202020",
          borderRadius: "6px",
          overflow: "hidden",
        }}
      >
        <div style={{ padding: "14px 16px", borderBottom: "1px solid #202020", display: "flex", alignItems: "center", justifyContent: "space-between" }}>
          <div style={{ display: "flex", alignItems: "center", gap: "8px" }}>
            <Clock size={15} color="#888888" />
            <span style={{ fontSize: "13px", fontWeight: 600, color: "#ffffff" }}>
              Releases & Rollbacks
            </span>
          </div>
          {actionNotice && (
            <span style={{ fontSize: "12px", color: "#34d399", display: "flex", alignItems: "center", gap: "4px" }}>
              <Check size={13} /> {actionNotice}
            </span>
          )}
        </div>

        <table style={{ width: "100%", borderCollapse: "collapse", textAlign: "left", fontSize: "13px" }}>
          <thead>
            <tr style={{ borderBottom: "1px solid #222222", backgroundColor: "#0d0d0d", color: "#666666" }}>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Version</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Status</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Filename</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>SHA-256 Hash</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Size</th>
              <th style={{ padding: "12px 16px", fontWeight: 500 }}>Changelog</th>
              <th style={{ padding: "12px 16px", fontWeight: 500, textAlign: "right" }}>Actions</th>
            </tr>
          </thead>
          <tbody>
            {versions.length === 0 ? (
              <tr>
                <td colSpan={7} style={{ padding: "28px", textAlign: "center", color: "#666666" }}>
                  {loading ? "Loading..." : "No versions recorded"}
                </td>
              </tr>
            ) : (
              versions.map((v) => (
                <tr
                  key={v.id}
                  style={{
                    borderBottom: "1px solid #1a1a1a",
                    transition: "background-color 0.1s ease",
                  }}
                  onMouseEnter={(e) => (e.currentTarget.style.backgroundColor = "#141414")}
                  onMouseLeave={(e) => (e.currentTarget.style.backgroundColor = "transparent")}
                >
                  <td style={{ padding: "12px 16px", color: "#ffffff", fontWeight: 600 }}>
                    v{v.version_str}
                  </td>
                  <td style={{ padding: "12px 16px" }}>
                    {v.is_latest === 1 ? (
                      <span
                        style={{
                          padding: "2px 8px",
                          borderRadius: "10px",
                          fontSize: "11px",
                          fontWeight: 600,
                          backgroundColor: "#064e3b",
                          color: "#34d399",
                          border: "1px solid #059669",
                        }}
                      >
                        Live
                      </span>
                    ) : (
                      <span
                        style={{
                          padding: "2px 8px",
                          borderRadius: "10px",
                          fontSize: "11px",
                          color: "#888888",
                          backgroundColor: "#1a1a1a",
                          border: "1px solid #2a2a2a",
                        }}
                      >
                        Archived
                      </span>
                    )}
                  </td>
                  <td style={{ padding: "12px 16px", color: "#aaaaaa" }}>
                    {v.file_name}
                  </td>
                  <td style={{ padding: "12px 16px" }}>
                    <span style={{ fontFamily: "var(--font-mono)", fontSize: "11px", color: "#888888" }}>
                      {v.sha256_hash.substring(0, 24)}...
                    </span>
                  </td>
                  <td style={{ padding: "12px 16px", color: "#888888", fontSize: "12px" }}>
                    {(v.file_size / 1024).toFixed(1)} KB
                  </td>
                  <td style={{ padding: "12px 16px", color: "#999999", fontSize: "12px" }}>
                    {v.changelog || "-"}
                  </td>
                  <td style={{ padding: "12px 16px", textAlign: "right" }}>
                    {v.is_latest === 1 ? (
                      <span style={{ fontSize: "11px", color: "#555555" }}>Active Payload</span>
                    ) : (
                      <div style={{ display: "flex", alignItems: "center", justifyContent: "flex-end", gap: "8px" }}>
                        <button
                          onClick={() => handleActivate(v)}
                          disabled={actionLoadingId === v.id}
                          style={{
                            backgroundColor: "#161616",
                            border: "1px solid #333333",
                            color: "#ffffff",
                            borderRadius: "4px",
                            padding: "4px 8px",
                            fontSize: "11px",
                            cursor: actionLoadingId === v.id ? "default" : "pointer",
                            display: "inline-flex",
                            alignItems: "center",
                            gap: "4px",
                          }}
                        >
                          <RotateCcw size={11} /> Rollback
                        </button>
                        <button
                          onClick={() => handleDelete(v)}
                          disabled={actionLoadingId === v.id}
                          style={{
                            backgroundColor: "#201010",
                            border: "1px solid #3d1c1c",
                            color: "#f87171",
                            borderRadius: "4px",
                            padding: "4px 8px",
                            fontSize: "11px",
                            cursor: actionLoadingId === v.id ? "default" : "pointer",
                            display: "inline-flex",
                            alignItems: "center",
                            gap: "4px",
                          }}
                        >
                          <Trash2 size={11} /> Delete
                        </button>
                      </div>
                    )}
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
