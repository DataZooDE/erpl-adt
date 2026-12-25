export const CONFIDENTIALITY = ['Public', 'Internal', 'Confidential'];

/** The listed level of a stored value, whatever its case; another value is kept as it is. */
export const confidentiality = (value: string): string =>
  CONFIDENTIALITY.find((item) => item.toLowerCase() === value.toLowerCase()) ?? value;
