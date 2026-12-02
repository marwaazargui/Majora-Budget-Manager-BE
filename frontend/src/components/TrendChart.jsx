import { Bar, BarChart, CartesianGrid, Cell, ResponsiveContainer, Tooltip, XAxis, YAxis } from 'recharts';
import { eur, monthLabel, monthShort } from '../utils.js';

// Bar chart of monthly totals; the selected month is drawn in the strong purple.
export default function TrendChart({ months, selected }) {
  const data = months.map((m) => ({ ...m, name: monthShort(m.month) }));
  return (
    <div className="chart" role="img" aria-label="Monthly spending trend">
      <ResponsiveContainer width="100%" height="100%">
        <BarChart data={data} margin={{ top: 8, right: 8, left: -8, bottom: 0 }}>
          <CartesianGrid vertical={false} stroke="#eceaf5" />
          <XAxis dataKey="name" axisLine={false} tickLine={false} tick={{ fontSize: 12, fill: '#6b6a85' }} />
          <YAxis axisLine={false} tickLine={false} tick={{ fontSize: 12, fill: '#6b6a85' }} />
          <Tooltip cursor={{ fill: 'rgba(109,61,232,0.06)' }} formatter={(v) => eur(v)} labelFormatter={(_, p) => monthLabel(p?.[0]?.payload?.month)} />
          <Bar dataKey="total" radius={[6, 6, 0, 0]} maxBarSize={42}>
            {data.map((d) => (
              <Cell key={d.month} fill={d.month === selected ? '#6d3de8' : '#ddd6fb'} />
            ))}
          </Bar>
        </BarChart>
      </ResponsiveContainer>
    </div>
  );
}
