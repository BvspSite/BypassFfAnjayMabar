const API_BASE = "/api/v1/web";

export interface UserSession {
  token: string;
  role: "admin" | "reseller";
  name: string;
  email: string;
  balance_keys?: number;
  is_unlimited?: boolean;
  can_reset_hwid?: boolean;
  can_disable_hwid?: boolean;
  can_ban_keys?: boolean;
  client_version?: string;
  secret_key?: string;
}

export interface SystemStats {
  total_licenses: number;
  active_licenses: number;
  banned_licenses: number;
  total_resellers: number;
  online_sessions: number;
  client_version: string;
  dll_version: string;
  current_version: string;
  latest_sha256: string;
  secret_key?: string;
}

export interface LicenseItem {
  licesne_key: string;
  user_label: string;
  reseller_name: string;
  hwid_val: string | null;
  hwid_lock: boolean;
  status: "active" | "banned" | "expired";
  expirty_timestamp: number;
  is_expirted: boolean;
  resets_used: number;
  max_resets: number;
  created_at: number;
  last_login_at: number;
}

export interface ResellerItem {
  id: number;
  reseller_name: string;
  email: string;
  token_secret: string;
  balance_keys: number;
  is_unlimited: boolean;
  can_reset_hwid: boolean;
  can_disable_hwid: boolean;
  can_ban_keys: boolean;
  is_active: boolean;
  client_version: string;
  total_keys_created: number;
}

export interface BannedHwid {
  id: number;
  hwid_val: string;
  reason: string | null;
  banned_at: number;
}

export interface VersionItem {
  id: number;
  version_str: string;
  file_name: string;
  sha256_hash: string;
  file_size: number;
  changelog: string;
  is_latest: number;
  created_at: number;
}

class ApiService {
  private token: string | null = null;

  constructor() {
    this.token = localStorage.getItem("tenzo_web_token");
  }

  setToken(token: string | null) {
    this.token = token;
    if (token) {
      localStorage.setItem("tenzo_web_token", token);
    } else {
      localStorage.removeItem("tenzo_web_token");
    }
  }

  private getHeaders(isFormData: boolean = false): HeadersInit {
    const headers: Record<string, string> = {};
    if (this.token) {
      headers["Authorization"] = `Bearer ${this.token}`;
    }
    if (!isFormData) {
      headers["Content-Type"] = "application/json";
    }
    return headers;
  }

  private async fetchWithAuth(url: string, init?: RequestInit): Promise<Response> {
    const isFormData = init?.body instanceof FormData;
    const headers = {
      ...(this.getHeaders(isFormData) as Record<string, string>),
      ...((init?.headers as Record<string, string>) || {})
    };
    const res = await fetch(url, { ...init, headers });
    if (res.status === 401) {
      this.setToken(null);
      localStorage.removeItem("tenzo_web_user");
      window.location.reload();
      throw new Error("Session expired or credentials changed. Re-login required.");
    }
    return res;
  }

  async logout(): Promise<void> {
    try {
      await fetch(`${API_BASE}/logout`, {
        method: "POST",
        headers: this.getHeaders()
      });
    } catch (_) {}
    this.setToken(null);
    localStorage.removeItem("tenzo_web_user");
  }

  async terminateAllSessions(): Promise<void> {
    await this.fetchWithAuth(`${API_BASE}/sessions/terminate-all`, {
      method: "POST"
    });
    this.setToken(null);
    localStorage.removeItem("tenzo_web_user");
  }

  async login(email: string, password: string): Promise<UserSession> {
    const res = await fetch(`${API_BASE}/login`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ email, password })
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Login failed" }));
      throw new Error(err.detail || "Authentication error");
    }
    const data = await res.json();
    this.setToken(data.token);
    return data;
  }

  async getStats(): Promise<SystemStats> {
    const res = await this.fetchWithAuth(`${API_BASE}/stats`);
    if (!res.ok) throw new Error("Failed to fetch dashboard stats");
    return res.json();
  }

  async getLicenses(search: string = ""): Promise<LicenseItem[]> {
    const q = search ? `?search=${encodeURIComponent(search)}` : "";
    const res = await this.fetchWithAuth(`${API_BASE}/licenses${q}`);
    if (!res.ok) throw new Error("Failed to load licenses");
    const data = await res.json();
    return data.licenses || [];
  }

  async createLicense(
    nickname: string,
    unit: string,
    amount: number,
    prefix: string,
    maxResets: number,
    hwidLock: boolean = true
  ): Promise<{ licesne_key: string; expirty_timestamp: number }> {
    const res = await this.fetchWithAuth(`${API_BASE}/licenses/create`, {
      method: "POST",
      body: JSON.stringify({
        nickname,
        unit,
        amount,
        prefix,
        max_resets: maxResets,
        hwid_lock: hwidLock
      })
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Failed to create license" }));
      throw new Error(err.detail || "Creation failed");
    }
    return res.json();
  }

  async updateLicense(
    licesne_key: string,
    action?: "ban" | "extend" | "reset_hwid",
    nickname?: string,
    extra_days?: number,
    hwid_lock?: boolean
  ): Promise<void> {
    const res = await fetch(`${API_BASE}/licenses/update`, {
      method: "POST",
      headers: this.getHeaders(),
      body: JSON.stringify({
        licesne_key,
        action,
        nickname,
        extra_days,
        hwid_lock
      })
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Update failed" }));
      throw new Error(err.detail || "Action failed");
    }
  }

  async deleteLicense(licesne_key: string): Promise<void> {
    const res = await fetch(`${API_BASE}/licenses/delete`, {
      method: "POST",
      headers: this.getHeaders(),
      body: JSON.stringify({ licesne_key })
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Delete failed" }));
      throw new Error(err.detail || "Deletion failed");
    }
  }

  async getResellers(): Promise<ResellerItem[]> {
    const res = await fetch(`${API_BASE}/resellers`, {
      headers: this.getHeaders()
    });
    if (!res.ok) throw new Error("Failed to load resellers");
    const data = await res.json();
    return data.resellers || [];
  }

  async createReseller(data: {
    reseller_name: string;
    email: string;
    password: string;
    balance_keys: number;
    is_unlimited: boolean;
    can_reset_hwid: boolean;
    can_disable_hwid: boolean;
    can_ban_keys: boolean;
  }): Promise<{ message: string; token_secret?: string }> {
    const res = await fetch(`${API_BASE}/resellers/create`, {
      method: "POST",
      headers: this.getHeaders(),
      body: JSON.stringify(data)
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Failed to create reseller" }));
      throw new Error(err.detail || "Error creating reseller");
    }
    return res.json();
  }

  async updateReseller(data: {
    reseller_id: number;
    balance_keys?: number;
    is_unlimited?: boolean;
    can_reset_hwid?: boolean;
    can_disable_hwid?: boolean;
    can_ban_keys?: boolean;
    is_active?: boolean;
    client_version?: string;
  }): Promise<void> {
    const res = await fetch(`${API_BASE}/resellers/update`, {
      method: "POST",
      headers: this.getHeaders(),
      body: JSON.stringify(data)
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Failed to update reseller" }));
      throw new Error(err.detail || "Error updating reseller");
    }
  }

  async deleteReseller(reseller_id: number, delete_keys: boolean = false): Promise<void> {
    const res = await fetch(`${API_BASE}/resellers/delete`, {
      method: "POST",
      headers: this.getHeaders(),
      body: JSON.stringify({ reseller_id, delete_keys })
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Failed to delete reseller" }));
      throw new Error(err.detail || "Error deleting reseller");
    }
  }

  async setResellerVersion(client_version: string): Promise<{ client_version: string; scope: string }> {
    const res = await fetch(`${API_BASE}/reseller/version`, {
      method: "POST",
      headers: this.getHeaders(),
      body: JSON.stringify({ client_version })
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Failed to update client version" }));
      throw new Error(err.detail || "Failed to update client version");
    }
    return res.json();
  }

  async clearResellerVersion(reseller_id?: number): Promise<void> {
    const q = reseller_id !== undefined ? `?reseller_id=${encodeURIComponent(reseller_id)}` : "";
    const res = await fetch(`${API_BASE}/reseller/version${q}`, {
      method: "DELETE",
      headers: this.getHeaders()
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Failed to reset client version" }));
      throw new Error(err.detail || "Failed to reset client version");
    }
  }

  async getBanned(): Promise<BannedHwid[]> {
    const res = await this.fetchWithAuth(`${API_BASE}/banned`);
    if (!res.ok) throw new Error("Failed to load banned HWIDs");
    const data = await res.json();
    return data.banned || [];
  }

  async unbanHwid(hwid_val: string): Promise<void> {
    const res = await fetch(`${API_BASE}/banned/remove`, {
      method: "POST",
      headers: this.getHeaders(),
      body: JSON.stringify({ hwid_val })
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Failed to unban HWID" }));
      throw new Error(err.detail || "Failed to unban HWID");
    }
  }

  async getVersions(): Promise<VersionItem[]> {
    const res = await fetch(`${API_BASE}/versions`, {
      headers: this.getHeaders()
    });
    if (!res.ok) throw new Error("Failed to load versions");
    const data = await res.json();
    return data.versions || [];
  }

  async uploadDllVersion(formData: FormData): Promise<{ sha256: string; message: string }> {
    const res = await fetch(`${API_BASE}/versions/upload`, {
      method: "POST",
      headers: this.getHeaders(true),
      body: formData
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Failed to upload DLL" }));
      throw new Error(err.detail || "Upload error");
    }
    return res.json();
  }

  async activateVersion(version_id: number): Promise<void> {
    const res = await fetch(`${API_BASE}/versions/activate`, {
      method: "POST",
      headers: this.getHeaders(),
      body: JSON.stringify({ version_id })
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Failed to activate version" }));
      throw new Error(err.detail || "Activation error");
    }
  }

  async deleteVersion(version_id: number): Promise<void> {
    const res = await fetch(`${API_BASE}/versions/delete`, {
      method: "POST",
      headers: this.getHeaders(),
      body: JSON.stringify({ version_id })
    });
    if (!res.ok) {
      const err = await res.json().catch(() => ({ detail: "Failed to delete version" }));
      throw new Error(err.detail || "Deletion error");
    }
  }
  async getBanner(): Promise<{ banner_url: string; banner_link: string }> {
    const res = await fetch(`${API_BASE}/banner`, {
      headers: this.getHeaders()
    });
    if (!res.ok) return { banner_url: "", banner_link: "https://www.youtube.com/@TenzoXCODE" };
    const data = await res.json();
    return {
      banner_url: data.custom_banner_url || "",
      banner_link: data.custom_banner_link || "https://www.youtube.com/@TenzoXCODE"
    };
  }

  async updateBanner(banner_url: string, banner_link: string): Promise<boolean> {
    const res = await fetch(`${API_BASE}/banner`, {
      method: "POST",
      headers: this.getHeaders(),
      body: JSON.stringify({ banner_url, banner_link })
    });
    return res.ok;
  }
}

export const api = new ApiService();
