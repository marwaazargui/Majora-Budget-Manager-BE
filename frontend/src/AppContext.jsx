import { createContext, useCallback, useContext, useEffect, useMemo, useState } from 'react';
import { api } from './api.js';
import { colorFor, currentMonth } from './utils.js';

const Ctx = createContext(null);
export const useApp = () => useContext(Ctx);

// Shared state: the selected month (top-right picker on every page), the list of
// months that have data, and the category list.
export function AppProvider({ children }) {
  const [month, setMonth] = useState('');
  const [months, setMonths] = useState([]);
  const [categories, setCategories] = useState([]);
  const [error, setError] = useState(null);
  const [ready, setReady] = useState(false);

  const reloadMeta = useCallback(async () => {
    try {
      const [m, c] = await Promise.all([api.months(), api.categories()]);
      setMonths(m.months);
      setCategories(c.categories);
      setError(null);
      setMonth((cur) => cur || m.months[0] || currentMonth());
    } catch (e) {
      setError(e);
    } finally {
      setReady(true);
    }
  }, []);

  useEffect(() => {
    reloadMeta();
  }, [reloadMeta]);

  const monthOptions = useMemo(() => {
    const set = new Set([...months, currentMonth()]);
    if (month) set.add(month);
    return [...set].sort().reverse();
  }, [months, month]);

  const value = { month, setMonth, monthOptions, categories, setCategories, reloadMeta, error, ready, colorOf: colorFor };
  return <Ctx.Provider value={value}>{children}</Ctx.Provider>;
}
