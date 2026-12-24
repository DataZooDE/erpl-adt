// What the server answers a tools/call with, for the transport tests.
export const ok = (data: unknown) => ({
  content: [{ type: 'text', text: JSON.stringify(data) }],
  structuredContent: data,
});

export const toolError = (text: string) => ({
  isError: true,
  content: [{ type: 'text', text }],
});
