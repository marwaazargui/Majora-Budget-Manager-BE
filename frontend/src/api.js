// All calls to the C++ API (Crow server). Paths start with /api and are proxied by Vite.

export class ApiError extends Error {
  constructor(message, status) {
    super(message);
    this.status = status;
  }
}

async function request(path, options = {}) {
  let res;
  try {
    res = await fetch('/api' + path, {
      ...options,
      headers: options.body ? { 'Content-Type': 'application/json' } : undefined,
    });
  } catch {
    throw new ApiError('Cannot reach the server. Is expense_server running?', 0);
  }
  const text = await res.text();
  let data = null;
  try {
    data = text ? JSON.parse(text) : null;
  } catch {
    /* not JSON */
  }
  if (!res.ok) throw new ApiError(data?.error || `Request failed (${res.status})`, res.status);
  return data;
}

function qs(params) {
  const p = new URLSearchParams();
  for (const [k, v] of Object.entries(params || {})) {
    if (v !== undefined && v !== null && v !== '') p.set(k, v);
  }
  const s = p.toString();
  return s ? `?${s}` : '';
}

const send = (method, path, body) =>
  request(path, { method, body: body === undefined ? undefined : JSON.stringify(body) });

export const api = {
  health: () => request('/health'),

  listExpenses: (params) => request('/expenses' + qs(params)),
  createExpense: (body) => send('POST', '/expenses', body),
  updateExpense: (id, body) => send('PUT', `/expenses/${id}`, body),
  deleteExpense: (id) => send('DELETE', `/expenses/${id}`),

  categories: () => request('/categories'),
  addCategory: (name) => send('POST', '/categories', { name }),
  removeCategory: (name) => request('/categories' + qs({ name }), { method: 'DELETE' }),

  budget: (month) => request('/budget' + qs({ month })),
  setBudget: (month, amount) => send('PUT', '/budget', { month, amount }),
  setCategoryBudget: (category, amount, month) =>
    send('PUT', '/budget/category', { category, amount, month }),

  months: () => request('/months'),
  dashboard: (month) => request('/dashboard' + qs({ month })),
  categoryAnalytics: (month) => request('/analytics/categories' + qs({ month })),
  monthlyAnalytics: (end, months = 6) => request('/analytics/monthly' + qs({ end, months })),

  monthlyReport: (month) => request('/reports/monthly' + qs({ month })),
  summaryReport: () => request('/reports/summary'),
  exportUrl: (month) => '/api/reports/export' + qs({ month }),
};
