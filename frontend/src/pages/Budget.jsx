import { useState } from 'react';
import { Bus, Film, FileText, HeartPulse, MoreHorizontal, Pencil, ShoppingBag, Tag, Utensils } from 'lucide-react';
import { api } from '../api.js';
import { useApp } from '../AppContext.jsx';
import AmountModal from '../components/AmountModal.jsx';
import BudgetAlert from '../components/BudgetAlert.jsx';
import MonthPicker from '../components/MonthPicker.jsx';
import PageHeader from '../components/PageHeader.jsx';
import { ErrorBox, Loading } from '../components/State.jsx';
import { useFetch } from '../hooks.js';
import { eur } from '../utils.js';

const ICONS = { Food: Utensils, Transport: Bus, Shopping: ShoppingBag, Bills: FileText, Entertainment: Film, Healthcare: HeartPulse, Others: MoreHorizontal };

export default function Budget() {
  const { month, colorOf } = useApp();
  const { data: b, error, loading, reload } = useFetch(() => api.budget(month), [month]);
  const [editing, setEditing] = useState(null); // null | {type:'month'} | {type:'category', name, budget}

  async function save(amount) {
    if (editing.type === 'month') await api.setBudget(month, amount);
    else await api.setCategoryBudget(editing.name, amount, month);
    setEditing(null);
    reload();
  }

  return (
    <>
      <PageHeader title="Budget" subtitle="Set and track your monthly budget">
        <MonthPicker />
      </PageHeader>

      {error ? (
        <ErrorBox error={error} onRetry={reload} />
      ) : !b ? (
        <Loading />
      ) : (
        <div className={loading ? 'fade' : ''}>
          <BudgetAlert status={b.status} percentUsed={b.percentUsed} />

          <section className="card">
            <div className="budget-top">
              <div>
                <p>Monthly Budget</p>
                <p className="big">{b.hasBudget ? eur(b.budget) : 'Not set'}</p>
              </div>
              <button className="btn primary no-print" onClick={() => setEditing({ type: 'month' })}>
                <Pencil size={14} aria-hidden="true" /> {b.hasBudget ? 'Edit Budget' : 'Set Budget'}
              </button>
            </div>
            <div className="budget-nums">
              <div>
                <span className="dot" style={{ background: '#6d3de8' }} /> Spent
                <p className="num-lg">{eur(b.spent)}</p>
              </div>
              {b.hasBudget && (
                <div>
                  <span className="dot" style={{ background: '#16a34a' }} /> Remaining
                  <p className={'num-lg ' + (b.remaining >= 0 ? 'good' : 'bad')}>{eur(b.remaining)}</p>
                </div>
              )}
            </div>
            {b.hasBudget && (
              <>
                <div className="bar" role="progressbar" aria-valuenow={Math.min(100, b.percentUsed)} aria-valuemin={0} aria-valuemax={100}>
                  <span style={{ width: Math.min(100, b.percentUsed) + '%', background: b.percentUsed >= 100 ? '#dc4a4a' : '#6d3de8' }} />
                </div>
                <p className="muted small">{b.percentUsed.toFixed(1)}% of budget used</p>
              </>
            )}
          </section>

          <section className="card">
            <h2>Category Budgets</h2>
            <ul className="cat-budgets">
              {b.categories.map((c) => {
                const Icon = ICONS[c.category] ?? Tag;
                const color = colorOf(c.category);
                const hasBudget = c.budget > 0;
                return (
                  <li key={c.category}>
                    <span className="cat-icon" style={{ background: color + '33', color: `color-mix(in srgb, ${color} 55%, #000)` }}>
                      <Icon size={18} aria-hidden="true" />
                    </span>
                    <span className="cat-name">{c.category}</span>
                    <span className="cat-budget">
                      {hasBudget ? eur(c.budget) : <span className="muted">No budget</span>}
                      <button className="icon-btn edit no-print" aria-label={`Edit ${c.category} budget`} onClick={() => setEditing({ type: 'category', name: c.category, budget: c.budget })}>
                        <Pencil size={14} />
                      </button>
                    </span>
                    <span className="cat-progress">
                      <span className="cat-progress-text">
                        <span>{eur(c.spent)}</span>
                        {hasBudget && <span className={c.over ? 'bad' : ''}>{c.percentUsed.toFixed(1)}%</span>}
                      </span>
                      <span className="bar thin">
                        <span style={{ width: (hasBudget ? Math.min(100, c.percentUsed) : 0) + '%', background: c.over ? '#dc4a4a' : color }} />
                      </span>
                    </span>
                  </li>
                );
              })}
            </ul>
          </section>
        </div>
      )}

      {editing && (
        <AmountModal
          title={editing.type === 'month' ? 'Monthly Budget' : `${editing.name} Budget`}
          label="Amount (€)"
          initial={editing.type === 'month' ? b.budget : editing.budget}
          onClose={() => setEditing(null)}
          onSave={save}
        />
      )}
    </>
  );
}
