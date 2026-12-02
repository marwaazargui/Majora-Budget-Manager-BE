import { Cell, Pie, PieChart, ResponsiveContainer } from 'recharts';
import { useApp } from '../AppContext.jsx';
import { eur } from '../utils.js';

// Donut chart with the total in the middle, plus the legend (amount and percentage).
export default function Donut({ categories, total }) {
  const { colorOf } = useApp();
  if (!categories.length) return <p className="muted pad">No expenses in this month.</p>;
  return (
    <div className="donut-wrap">
      <div className="donut" aria-hidden="true">
        <ResponsiveContainer width="100%" height="100%">
          <PieChart>
            <Pie data={categories} dataKey="total" nameKey="category" innerRadius="68%" outerRadius="100%" stroke="none" startAngle={90} endAngle={-270}>
              {categories.map((c) => (
                <Cell key={c.category} fill={colorOf(c.category)} />
              ))}
            </Pie>
          </PieChart>
        </ResponsiveContainer>
        <div className="donut-center">
          <strong>{eur(total)}</strong>
          <span className="muted small">Total</span>
        </div>
      </div>
      <ul className="legend">
        {categories.map((c) => (
          <li key={c.category}>
            <span className="dot" style={{ background: colorOf(c.category) }} />
            <span className="legend-name">{c.category}</span>
            <span className="legend-amount">{eur(c.total)}</span>
            <span className="legend-pct muted">{c.percent.toFixed(1)}%</span>
          </li>
        ))}
      </ul>
    </div>
  );
}
