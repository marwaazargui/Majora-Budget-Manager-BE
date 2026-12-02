import { useState } from 'react';
import { api } from '../api.js';
import { useApp } from '../AppContext.jsx';
import { today } from '../utils.js';
import Modal from './Modal.jsx';

// Add / edit form. `expense` = null means "add".
export default function ExpenseModal({ expense, onClose, onSaved }) {
  const { categories } = useApp();
  const [form, setForm] = useState({
    description: expense?.description ?? '',
    amount: expense ? String(expense.amount) : '',
    category: expense?.category ?? categories[0] ?? '',
    date: expense?.date ?? today(),
  });
  const [error, setError] = useState('');
  const [saving, setSaving] = useState(false);

  const set = (key) => (e) => setForm((f) => ({ ...f, [key]: e.target.value }));

  async function submit(e) {
    e.preventDefault();
    const amount = Number(form.amount);
    if (!form.description.trim()) return setError('Description is required');
    if (!Number.isFinite(amount) || amount <= 0) return setError('Amount must be greater than 0');
    if (!form.date) return setError('Pick a date');

    const body = { ...form, description: form.description.trim(), amount };
    setSaving(true);
    setError('');
    try {
      if (expense) await api.updateExpense(expense.id, body);
      else await api.createExpense(body);
      onSaved();
    } catch (err) {
      setError(err.message);
      setSaving(false);
    }
  }

  return (
    <Modal title={expense ? 'Edit Expense' : 'Add Expense'} onClose={onClose}>
      <form onSubmit={submit} className="form" noValidate>
        <label>
          Description
          <input value={form.description} onChange={set('description')} maxLength={100} autoFocus />
        </label>
        <div className="row">
          <label>
            Amount (€)
            <input type="number" step="0.01" min="0" inputMode="decimal" value={form.amount} onChange={set('amount')} />
          </label>
          <label>
            Date
            <input type="date" value={form.date} onChange={set('date')} />
          </label>
        </div>
        <label>
          Category
          <select value={form.category} onChange={set('category')}>
            {categories.map((c) => (
              <option key={c}>{c}</option>
            ))}
          </select>
        </label>
        {error && (
          <p className="form-error" role="alert">
            {error}
          </p>
        )}
        <div className="modal-actions">
          <button type="button" className="btn ghost" onClick={onClose}>
            Cancel
          </button>
          <button type="submit" className="btn primary" disabled={saving}>
            {saving ? 'Saving…' : 'Save'}
          </button>
        </div>
      </form>
    </Modal>
  );
}
