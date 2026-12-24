/** Code-point order, as SQL sorts. */
export const order = (a: string, b: string): number => (a < b ? -1 : a > b ? 1 : 0);
