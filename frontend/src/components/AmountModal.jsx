import { useState } from 'react';
import Modal from './Modal.jsx';

// Small "enter an amount" dialog used for monthly and category budgets.
export default function AmountModal({ title, label, initial, onClose, onSave }) {
  const [value, setValue] = useState(initial > 0 ? String(initial) : '');
  const [error, setError] = useState('');
  const [saving, setSaving] = useState(false);

  async function submit(e) {
    e.preventDefault();
    const amount = value.trim() === '' ? 0 : Number(value);
    if (!Number.isFinite(amount) || amount < 0) return setError('Enter a positive amount');
    setSaving(true);
    try {
      await onSave(amount);
    } catch (err) {
      setError(err.message);
      setSaving(false);
    }
  }

  return (
    <Modal title={title} onClose={onClose}>
      <form onSubmit={submit} className="form" noValidate>
        <label>
          {label}
          <input type="number" step="0.01" min="0" inputMode="decimal" value={value} onChange={(e) => setValue(e.target.value)} autoFocus />
        </label>
        <p className="muted small">Leave empty (or 0) to remove the budget.</p>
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
