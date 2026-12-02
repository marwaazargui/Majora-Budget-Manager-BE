const euro = new Intl.NumberFormat('en-IE', { style: 'currency', currency: 'EUR' });

export const eur = (n) => euro.format(Number.isFinite(n) ? n : 0);

const parts = (month) => {
  const [y, m] = month.split('-').map(Number);
  return new Date(Date.UTC(y, m - 1, 1));
};

export const monthLabel = (month) =>
  month ? parts(month).toLocaleDateString('en-GB', { month: 'short', year: 'numeric', timeZone: 'UTC' }) : '';

export const monthShort = (month) =>
  month ? parts(month).toLocaleDateString('en-GB', { month: 'short', timeZone: 'UTC' }) : '';

export const dateLabel = (iso) => {
  const [y, m, d] = iso.split('-').map(Number);
  return new Date(Date.UTC(y, m - 1, d)).toLocaleDateString('en-US', {
    month: 'short',
    day: 'numeric',
    year: 'numeric',
    timeZone: 'UTC',
  });
};

export const currentMonth = () => {
  const d = new Date();
  return `${d.getFullYear()}-${String(d.getMonth() + 1).padStart(2, '0')}`;
};

export const today = () => {
  const d = new Date();
  return `${currentMonth()}-${String(d.getDate()).padStart(2, '0')}`;
};

const PALETTE = {
  Food: '#8b5cf6',
  Transport: '#4f9cf9',
  Shopping: '#f472b6',
  Bills: '#fdb45c',
  Entertainment: '#fcd34d',
  Healthcare: '#34d399',
  Others: '#c4b5fd',
};
const EXTRA = ['#2dd4bf', '#fb7185', '#a3e635', '#38bdf8', '#f59e0b', '#818cf8'];

// Stable colour per category name (known names keep their colour; new ones get one by hash).
export function colorFor(name) {
  if (PALETTE[name]) return PALETTE[name];
  let h = 0;
  for (const ch of name) h = (h * 31 + ch.charCodeAt(0)) >>> 0;
  return EXTRA[h % EXTRA.length];
}
