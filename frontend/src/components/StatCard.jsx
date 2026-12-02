export default function StatCard({ icon: Icon, tone = 'purple', label, value, valueClass = '', note }) {
  return (
    <section className="card stat">
      <span className={`stat-icon ${tone}`}>
        <Icon size={18} aria-hidden="true" />
      </span>
      <p className="muted">{label}</p>
      <p className={`stat-value ${valueClass}`}>{value}</p>
      {note}
    </section>
  );
}
