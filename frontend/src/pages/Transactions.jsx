import { useState } from 'react';
import { ChevronLeft, ChevronRight, Pencil, Plus, Search, Trash2 } from 'lucide-react';
import { api } from '../api.js';
import { useApp } from '../AppContext.jsx';
import ExpenseModal from '../components/ExpenseModal.jsx';
import MonthPicker from '../components/MonthPicker.jsx';
import PageHeader from '../components/PageHeader.jsx';
import { ErrorBox, Loading } from '../components/State.jsx';
import { useDebounced, useFetch } from '../hooks.js';
import { dateLabel, eur } from '../utils.js';

const PAGE_SIZE = 5;

function Tag({ name }) {
  const { colorOf } = useApp();
  const c = colorOf(name);
  return (
    <span className="tag" style={{ background: c + '33', color: `color-mix(in srgb, ${c} 55%, #000)` }}>
      {name}
    </span>
  );
}

export default function Transactions() {
  const { month, categories, reloadMeta } = useApp();
  const [search, setSearch] = useState('');
  const [category, setCategory] = useState('');
  const [page, setPage] = useState(1);
  const [editing, setEditing] = useState(undefined); // undefined = closed, null = add, object = edit
  const [actionError, setActionError] = useState('');
  const q = useDebounced(search);

  const { data, error, loading, reload } = useFetch(
    () => api.listExpenses({ month, category, search: q, sort: 'date_desc' }),
    [month, category, q]
  );

  const list = data?.expenses ?? [];
  const pages = Math.max(1, Math.ceil(list.length / PAGE_SIZE));
  const current = Math.min(page, pages);
  const visible = list.slice((current - 1) * PAGE_SIZE, current * PAGE_SIZE);
  const from = list.length ? (current - 1) * PAGE_SIZE + 1 : 0;

  async function remove(e) {
    if (!window.confirm(`Delete "${e.description}" (${eur(e.amount)})?`)) return;
    try {
      setActionError('');
      await api.deleteExpense(e.id);
      reload();
      reloadMeta();
    } catch (err) {
      setActionError(err.message);
    }
  }

  function saved() {
    setEditing(undefined);
    reload();
    reloadMeta();
  }

  const pageNumbers = Array.from({ length: pages }, (_, i) => i + 1).slice(Math.max(0, current - 3), Math.max(0, current - 3) + 5);

  return (
    <>
      <PageHeader title="Transactions" subtitle="Manage your expense records">
        <button className="btn primary" onClick={() => setEditing(null)}>
          <Plus size={16} aria-hidden="true" /> Add Expense
        </button>
      </PageHeader>

      <section className="card">
        <div className="toolbar no-print">
          <label className="search">
            <Search size={16} aria-hidden="true" />
            <span className="sr-only">Search description</span>
            <input placeholder="Search description…" value={search} onChange={(e) => { setSearch(e.target.value); setPage(1); }} />
          </label>
          <select className="select" aria-label="Category" value={category} onChange={(e) => { setCategory(e.target.value); setPage(1); }}>
            <option value="">All Categories</option>
            {categories.map((c) => (
              <option key={c}>{c}</option>
            ))}
          </select>
          <MonthPicker />
        </div>

        {actionError && <p className="form-error" role="alert">{actionError}</p>}

        {error ? (
          <ErrorBox error={error} onRetry={reload} />
        ) : !data ? (
          <Loading />
        ) : (
          <>
            <div className="table-wrap">
              <table className={loading ? 'fade' : ''}>
                <thead>
                  <tr>
                    <th>Date</th>
                    <th>Description</th>
                    <th>Category</th>
                    <th className="num">Amount</th>
                    <th className="actions-col no-print">Actions</th>
                  </tr>
                </thead>
                <tbody>
                  {visible.map((e) => (
                    <tr key={e.id}>
                      <td>{dateLabel(e.date)}</td>
                      <td>{e.description}</td>
                      <td>
                        <Tag name={e.category} />
                      </td>
                      <td className="num">{eur(e.amount)}</td>
                      <td className="actions-col no-print">
                        <button className="icon-btn edit" aria-label={`Edit ${e.description}`} onClick={() => setEditing(e)}>
                          <Pencil size={16} />
                        </button>
                        <button className="icon-btn del" aria-label={`Delete ${e.description}`} onClick={() => remove(e)}>
                          <Trash2 size={16} />
                        </button>
                      </td>
                    </tr>
                  ))}
                  {!visible.length && (
                    <tr>
                      <td colSpan={5} className="empty">
                        No transactions found.
                      </td>
                    </tr>
                  )}
                </tbody>
              </table>
            </div>

            <div className="table-foot">
              <span className="muted small">
                Showing {from}–{from ? from + visible.length - 1 : 0} of {list.length} transactions
              </span>
              <nav className="pager no-print" aria-label="Pages">
                <button className="page-btn" disabled={current === 1} onClick={() => setPage(current - 1)} aria-label="Previous page">
                  <ChevronLeft size={16} />
                </button>
                {pageNumbers.map((n) => (
                  <button key={n} className={'page-btn' + (n === current ? ' active' : '')} onClick={() => setPage(n)} aria-current={n === current ? 'page' : undefined}>
                    {n}
                  </button>
                ))}
                <button className="page-btn" disabled={current === pages} onClick={() => setPage(current + 1)} aria-label="Next page">
                  <ChevronRight size={16} />
                </button>
              </nav>
            </div>
          </>
        )}
      </section>

      {editing !== undefined && <ExpenseModal expense={editing} onClose={() => setEditing(undefined)} onSaved={saved} />}
    </>
  );
}
