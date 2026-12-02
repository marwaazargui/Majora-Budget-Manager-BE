import { AlertTriangle } from 'lucide-react';

// Shows the budget warning from the C++ BudgetManager (80% reached / exceeded).
export default function BudgetAlert({ status, percentUsed }) {
  const exceeded = status.startsWith('Budget exceeded');
  const warning = status.startsWith('Warning');
  if (!exceeded && !warning) return null;
  return (
    <div className={'alert ' + (exceeded ? 'danger' : 'warn')} role="alert">
      <AlertTriangle size={18} aria-hidden="true" />
      <span>
        {exceeded ? 'Budget exceeded' : status.replace('Warning: ', 'Heads up: ')} — {percentUsed.toFixed(1)}% of this month&apos;s budget used.
      </span>
    </div>
  );
}
