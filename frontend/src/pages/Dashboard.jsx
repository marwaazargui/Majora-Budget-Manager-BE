import { ArrowDown, ArrowUp, Receipt, Target, TrendingDown } from 'lucide-react';
import { api } from '../api.js';
import { useApp } from '../AppContext.jsx';
import BudgetAlert from '../components/BudgetAlert.jsx';
import Donut from '../components/Donut.jsx';
import MonthPicker from '../components/MonthPicker.jsx';
import PageHeader from '../components/PageHeader.jsx';
import StatCard from '../components/StatCard.jsx';
import { ErrorBox, Loading } from '../components/State.jsx';
import TrendChart from '../components/TrendChart.jsx';
import { useFetch } from '../hooks.js';
import { eur } from '../utils.js';

export default function Dashboard() {
  const { month } = useApp();
  const { data: d, error, loading, reload } = useFetch(() => api.dashboard(month), [month]);

  return (
    <>
      <PageHeader title="Dashboard" subtitle="Overview of your expenses">
        <MonthPicker />
      </PageHeader>

      {error ? (
        <ErrorBox error={error} onRetry={reload} />
      ) : !d ? (
        <Loading />
      ) : (
        <div className={loading ? 'fade' : ''}>
          <BudgetAlert status={d.budgetStatus} percentUsed={d.percentUsed} />

          <div className="grid-4">
            <StatCard
              icon={Receipt}
              label="Total Expenses"
              value={eur(d.totalSpent)}
              note={
                d.previousMonthTotal > 0 && (
                  <p className={'delta ' + (d.changePercent > 0 ? 'bad' : 'good')}>
                    {d.changePercent > 0 ? <ArrowUp size={12} /> : <ArrowDown size={12} />}
                    {d.changePercent > 0 ? '+' : ''}
                    {d.changePercent.toFixed(0)}% from last month
                  </p>
                )
              }
            />
            <StatCard icon={Target} label="Monthly Budget" value={d.hasBudget ? eur(d.monthlyBudget) : 'Not set'} />
            <StatCard
              icon={TrendingDown}
              tone="green"
              label="Remaining"
              value={d.hasBudget ? eur(d.remaining) : '—'}
              valueClass={d.hasBudget ? (d.remaining >= 0 ? 'good' : 'bad') : ''}
            />
            <StatCard icon={Receipt} label="Transactions" value={d.transactionCount} />
          </div>

          <div className="grid-2">
            <section className="card">
              <h2>Spending by Category</h2>
              <Donut categories={d.categories} total={d.totalSpent} />
            </section>
            <section className="card">
              <h2>Monthly Spending Trend</h2>
              <TrendChart months={d.trend} selected={month} />
            </section>
          </div>
        </div>
      )}
    </>
  );
}
