import { NavLink, Outlet } from 'react-router-dom';
import { BarChart3, FileText, LayoutDashboard, ListChecks, Settings, Wallet } from 'lucide-react';
import { useApp } from '../AppContext.jsx';
import { ErrorBox, Loading } from './State.jsx';

const NAV = [
  { to: '/', label: 'Dashboard', icon: LayoutDashboard, end: true },
  { to: '/transactions', label: 'Transactions', icon: ListChecks },
  { to: '/analytics', label: 'Analytics', icon: BarChart3 },
  { to: '/budget', label: 'Budget', icon: Wallet },
  { to: '/reports', label: 'Reports', icon: FileText },
];

function NavItem({ to, label, icon: Icon, end }) {
  return (
    <NavLink to={to} end={end} className={({ isActive }) => 'nav-item' + (isActive ? ' active' : '')}>
      <Icon size={18} aria-hidden="true" />
      <span>{label}</span>
    </NavLink>
  );
}

export default function Layout() {
  const { ready, error, reloadMeta, month } = useApp();
  return (
    <div className="shell">
      <aside className="sidebar">
        <div className="brand">
          <span className="brand-mark">
            <Wallet size={20} aria-hidden="true" />
          </span>
          <span className="brand-name">Expense Tracker</span>
        </div>
        <nav aria-label="Main">
          {NAV.map((n) => (
            <NavItem key={n.to} {...n} />
          ))}
        </nav>
        <div className="sidebar-bottom">
          <NavItem to="/settings" label="Settings" icon={Settings} />
        </div>
      </aside>
      <main className="content">
        {!ready ? (
          <Loading />
        ) : error ? (
          <ErrorBox error={error} onRetry={reloadMeta} />
        ) : month ? (
          <Outlet />
        ) : (
          <Loading />
        )}
      </main>
    </div>
  );
}
