import { useEffect, useState } from 'react';
import { BarChart3, Download, FileText, Printer } from 'lucide-react';
import { api } from '../api.js';
import { useApp } from '../AppContext.jsx';
import MonthPicker from '../components/MonthPicker.jsx';
import PageHeader from '../components/PageHeader.jsx';
import { ErrorBox, Loading } from '../components/State.jsx';
import { dateLabel, eur, monthLabel } from '../utils.js';

function Row({ label, value, tone }) {
  return (
    <li>
      <span>{label}</span>
      <strong className={tone}>{value}</strong>
    </li>
  );
}

export default function Reports() {
  const { month, setMonth } = useApp();
  const [type, setType] = useState('monthly');
  const [report, setReport] = useState(null);
  const [error, setError] = useState(null);
  const [busy, setBusy] = useState(false);

  async function generate() {
    setBusy(true);
    try {
      const r = type === 'monthly' ? await api.monthlyReport(month) : await api.summaryReport();
      setReport(r);
      setError(null);
    } catch (e) {
      setError(e);
    } finally {
      setBusy(false);
    }
  }

  // build the first report automatically
  useEffect(() => {
    generate();
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  return (
    <>
      <PageHeader title="Reports" subtitle="Generate and export expense reports" />

      <section className="card no-print">
        <div className="report-controls">
          <label className="field">
            Report Type
            <select className="select" value={type} onChange={(e) => setType(e.target.value)}>
              <option value="monthly">Monthly Summary</option>
              <option value="summary">Overall Summary</option>
            </select>
          </label>
          <div className="field">
            Month
            <MonthPicker value={month} onChange={setMonth} disabled={type === 'summary'} />
          </div>
          <button className="btn primary" onClick={generate} disabled={busy}>
            <BarChart3 size={16} aria-hidden="true" /> {busy ? 'Working…' : 'Generate'}
          </button>
        </div>
      </section>

      {error ? (
        <ErrorBox error={error} onRetry={generate} />
      ) : !report ? (
        <Loading />
      ) : (
        <section className="card" id="report">
          <div className="report-title">
            <h2>{report.type === 'monthly' ? `Monthly Summary – ${monthLabel(report.month)}` : 'Overall Summary'}</h2>
            <FileText size={20} className="brand-text" aria-hidden="true" />
          </div>

          {report.type === 'monthly' ? (
            <ul className="rows">
              <Row label="Total Expenses" value={eur(report.totalExpenses)} />
              <Row label="Monthly Budget" value={report.hasBudget ? eur(report.monthlyBudget) : 'Not set'} />
              {report.hasBudget && <Row label="Remaining" value={eur(report.remaining)} tone={report.remaining >= 0 ? 'good' : 'bad'} />}
              <Row label="Budget Status" value={report.status} />
              <Row label="Biggest Category" value={report.transactionCount ? `${report.biggestCategory} (${eur(report.biggestCategoryAmount)})` : '—'} />
              <Row label="Average Expense" value={eur(report.averageExpense)} />
              <Row label="Number of Transactions" value={report.transactionCount} />
            </ul>
          ) : (
            <ul className="rows">
              <Row label="Total Spent" value={eur(report.totalSpent)} />
              <Row label="Number of Transactions" value={report.transactionCount} />
              <Row label="Average Expense" value={eur(report.averageExpense)} />
              <Row label="Months With Data" value={report.monthCount} />
              <Row label="Period" value={report.firstDate ? `${dateLabel(report.firstDate)} – ${dateLabel(report.lastDate)}` : '—'} />
              <Row label="Biggest Category" value={report.transactionCount ? `${report.biggestCategory} (${eur(report.biggestCategoryAmount)})` : '—'} />
              <Row label="Largest Expense" value={report.transactionCount ? `${report.biggestExpenseDescription} (${eur(report.biggestExpenseAmount)})` : '—'} />
            </ul>
          )}

          <div className="report-actions no-print">
            <a className="btn outline" href={api.exportUrl(report.type === 'monthly' ? report.month : '')} download>
              <Download size={16} aria-hidden="true" /> Export to Excel (CSV)
            </a>
            <button className="btn primary" onClick={() => window.print()}>
              <Printer size={16} aria-hidden="true" /> Print Report
            </button>
          </div>
        </section>
      )}
    </>
  );
}
