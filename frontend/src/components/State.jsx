export function Loading({ text = 'Loading…' }) {
  return (
    <div className="state" role="status">
      {text}
    </div>
  );
}

export function ErrorBox({ error, onRetry }) {
  return (
    <div className="state error" role="alert">
      <strong>Something went wrong</strong>
      <p>{error?.message || 'Unknown error'}</p>
      {error?.status === 0 && (
        <p className="muted">
          Start the C++ server first (<code>expense_server</code>), then try again.
        </p>
      )}
      {onRetry && (
        <button className="btn" onClick={onRetry}>
          Try again
        </button>
      )}
    </div>
  );
}
