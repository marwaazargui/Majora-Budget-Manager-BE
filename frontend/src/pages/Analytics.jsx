import { useState } from 'react';
import { Bar, BarChart, CartesianGrid, Cell, ResponsiveContainer, Tooltip, XAxis, YAxis } from 'recharts';
import { api } from '../api.js';
import { useApp } from '../AppContext.jsx';
import Donut from '../components/Donut.jsx';
import MonthPicker from '../components/MonthPicker.jsx';
import PageHeader from '../components/PageHeader.jsx';
import { ErrorBox, Loading } from '../components/State.jsx';
import TrendChart from '../components/TrendChart.jsx';
import { useFetch } from '../hooks.js';
import { eur, monthLabel } from '../utils.js';

function ByCategory({ month }) {
  const { colorOf } = useApp();
  const { data, error, reload } = useFetch(() => api.categoryAnalytics(month), [month]);
  if (error) return <ErrorBox error={error} onRetry={reload} />;
  if (!data) return <Loading />;
  return (
    <>
      <div className="pad">
        <Donut categories={data.categories} total={data.total} />
      </div>
      <div className="pad top-line">
        <h2>Category Comparison</h2>
        <div className="chart tall" role="img" aria-label="Spending per category">
          <ResponsiveContainer width="100%" height="100%">
            <BarChart data={data.categories} margin={{ top: 8, right: 8, left: -8, bottom: 0 }}>
              <CartesianGrid vertical={false} stroke="#eceaf5" />
              <XAxis dataKey="category" axisLine={false} tickLine={false} tick={{ fontSize: 12, fill: '#6b6a85' }} />
              <YAxis axisLine={false} tickLine={false} tick={{ fontSize: 12, fill: '#6b6a85' }} />
              <Tooltip cursor={{ fill: 'rgba(109,61,232,0.06)' }} formatter={(v) => eur(v)} />
              <Bar dataKey="total" radius={[6, 6, 0, 0]} maxBarSize={42}>
                {data.categories.map((c) => (
                  <Cell key={c.category} fill={colorOf(c.category)} />
                ))}
              </Bar>
            </BarChart>
          </ResponsiveContainer>
        </div>
      </div>
    </>
  );
}

function ByMonth({ month }) {
  const { data, error, reload } = useFetch(() => api.monthlyAnalytics(month, 6), [month]);
  if (error) return <ErrorBox error={error} onRetry={reload} />;
  if (!data) return <Loading />;
  const newestFirst = [...data.months].reverse();
  return (
    <div className="pad">
      <h2>Monthly Spending Trend</h2>
      <TrendChart months={data.months} selected={month} />
      <ul className="rows">
        {newestFirst.map((m) => (
          <li key={m.month}>
            <span>{monthLabel(m.month)}</span>
            <strong>{eur(m.total)}</strong>
          </li>
        ))}
      </ul>
    </div>
  );
}

export default function Analytics() {
  const { month } = useApp();
  const [tab, setTab] = useState('category');
  return (
    <>
      <PageHeader title="Analytics" subtitle="Insights into your spending">
        <MonthPicker />
      </PageHeader>
      <section className="card flush">
        <div className="tabs" role="tablist">
          <button role="tab" aria-selected={tab === 'category'} className={tab === 'category' ? 'active' : ''} onClick={() => setTab('category')}>
            By Category
          </button>
          <button role="tab" aria-selected={tab === 'month'} className={tab === 'month' ? 'active' : ''} onClick={() => setTab('month')}>
            By Month
          </button>
        </div>
        {tab === 'category' ? <ByCategory month={month} /> : <ByMonth month={month} />}
      </section>
    </>
  );
}
