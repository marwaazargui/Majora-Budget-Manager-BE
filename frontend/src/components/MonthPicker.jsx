import { Calendar, ChevronDown } from 'lucide-react';
import { useApp } from '../AppContext.jsx';
import { monthLabel } from '../utils.js';

export default function MonthPicker({ value, onChange, disabled, label = 'Month' }) {
  const { month, setMonth, monthOptions } = useApp();
  const current = value ?? month;
  const change = onChange ?? setMonth;
  return (
    <label className={'picker' + (disabled ? ' disabled' : '')}>
      <Calendar size={16} aria-hidden="true" />
      <span className="sr-only">{label}</span>
      <select value={current} onChange={(e) => change(e.target.value)} disabled={disabled}>
        {monthOptions.map((m) => (
          <option key={m} value={m}>
            {monthLabel(m)}
          </option>
        ))}
      </select>
      <ChevronDown size={16} aria-hidden="true" />
    </label>
  );
}
