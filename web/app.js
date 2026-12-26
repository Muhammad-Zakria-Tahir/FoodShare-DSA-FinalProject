const USE_MOCK = true;

const API_BASE = "http://localhost:8080";

function getSession() {
  return {
    token: localStorage.getItem("fs_token") || "",
    role: Number(localStorage.getItem("fs_role") ?? 0),
    username: localStorage.getItem("fs_user") || ""
  };
}

function saveSession(token, role, username) {
  localStorage.setItem("fs_token", token);
  localStorage.setItem("fs_role", String(role));
  localStorage.setItem("fs_user", username);
}

function clearSession() {
  localStorage.removeItem("fs_token");
  localStorage.removeItem("fs_role");
  localStorage.removeItem("fs_user");
}

async function apiFetch(path, options = {}) {
  const { token } = getSession();

  const headers = {
    "Content-Type": "application/json",
    ...(options.headers || {})
  };

  if (token) {
    headers["Authorization"] = `Bearer ${token}`;
  }

  const res = await fetch(`${API_BASE}${path}`, {
    ...options,
    headers
  });

  const data = await res.json().catch(() => ({}));

  if (!res.ok) {
    const msg = data.error || `Request failed (${res.status})`;
    const hint = data.hint ? ` — ${data.hint}` : "";

    throw new Error(msg + hint);
  }

  return data;
}

function formatExpiry(epochSec) {
  const diffMin = Math.round(
    (epochSec - Date.now() / 1000) / 60
  );

  if (diffMin <= 0) {
    return {
      text: "Expired",
      urgent: true
    };
  }

  if (diffMin <= 120) {
    return {
      text: `⏰ Urgent: ${diffMin} min left`,
      urgent: true
    };
  }

  const hrs = Math.round(diffMin / 60);

  return {
    text: `🕒 ${hrs} h left`,
    urgent: false
  };
}