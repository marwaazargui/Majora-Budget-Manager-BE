import { useState } from 'react';
import { Plus, Trash2 } from 'lucide-react';
import { api } from '../api.js';
import { useApp } from '../AppContext.jsx';
import PageHeader from '../components/PageHeader.jsx';
import { useFetch } from '../hooks.js';

export default function Settings() {
  const { categories, setCategories, colorOf, reloadMeta } = useApp();
  const [name, setName] = useState('');
  const [error, setError] = useState('');
  const health = useFetch(() => api.health(), []);

  async function add(e) {
    e.preventDefault();
    try {
      setError('');
      const r = await api.addCategory(name.trim());
      setCategories(r.categories);
      setName('');
    } catch (err) {
      setError(err.message);
    }
  }

  async function remove(c) {
    if (!window.confirm(`Remove the category "${c}"?`)) return;
    try {
      setError('');
      const r = await api.removeCategory(c);
      setCategories(r.categories);
      reloadMeta();
    } catch (err) {
      setError(err.message);
    }
  }

  return (
    <>
      <PageHeader title="Settings" subtitle="Manage categories and check the server" />

      <section className="card">
        <h2>Categories</h2>
        <form className="inline-form" onSubmit={add}>
          <input value={name} onChange={(e) => setName(e.target.value)} placeholder="New category name" maxLength={30} aria-label="New category name" />
          <button className="btn primary" disabled={!name.trim()}>
            <Plus size={16} aria-hidden="true" /> Add
          </button>
        </form>
        {error && <p className="form-error" role="alert">{error}</p>}
        <ul className="rows">
          {categories.map((c) => (
            <li key={c}>
              <span>
                <span className="dot" style={{ background: colorOf(c) }} /> {c}
              </span>
              <button className="icon-btn del" aria-label={`Remove ${c}`} onClick={() => remove(c)}>
                <Trash2 size={16} />
              </button>
            </li>
          ))}
        </ul>
      </section>

      <section className="card">
        <h2>Server</h2>
        {health.error ? (
          <p className="bad">Not reachable: {health.error.message}</p>
        ) : health.data ? (
          <p>
            API status: <strong className={health.data.status === 'ok' ? 'good' : 'bad'}>{health.data.status}</strong> · {health.data.expenses} expenses stored
          </p>
        ) : (
          <p className="muted">Checking…</p>
        )}
      </section>
    </>
  );
}
