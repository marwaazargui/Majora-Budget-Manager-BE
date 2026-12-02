import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';

// The C++ server (expense_server) listens on 127.0.0.1:18080.
// The proxy below forwards every /api/... request to it, so the browser never
// has to deal with CORS during development.
export default defineConfig({
  plugins: [react()],
  server: {
    port: 5173,
    proxy: {
      '/api': 'http://127.0.0.1:18080',
    },
  },
});
