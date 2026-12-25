import { defineConfig } from 'vitest/config';

// The recorded times are UTC; a test that is about zones sets its own.
process.env.TZ = 'UTC';

export default defineConfig({
  test: {
    include: ['test/**/*.test.{ts,mjs}'],
    environment: 'happy-dom',
  },
});
