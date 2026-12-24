// An SVG that came as text from a server, rebuilt node by node from an allow list: only drawing
// elements and attributes survive, and nothing in it can run or load anything. The result is a DOM
// node to insert; the text itself must never reach innerHTML or unsafeHTML.

const SVG_NS = 'http://www.w3.org/2000/svg';
const XLINK_NS = 'http://www.w3.org/1999/xlink';

// No script, foreignObject, style, image, use, a or animation: none is needed to draw a diagram.
const ELEMENTS = new Set([
  'svg', 'g', 'defs', 'desc', 'title', 'rect', 'circle', 'ellipse', 'line', 'polyline', 'polygon', 'path',
  'text', 'tspan', 'marker', 'linearGradient', 'radialGradient', 'stop', 'clipPath', 'pattern', 'mask',
]);

/** True when every url() in a value points into the document itself. */
function localUrlsOnly(value: string): boolean {
  return !/url\s*\((?!\s*["']?\s*#)/i.test(value);
}

function allowed(attribute: Attr): boolean {
  const name = attribute.localName.toLowerCase();
  const value = attribute.value;
  if (attribute.name.toLowerCase().startsWith('on') || name.startsWith('on')) return false;
  if (attribute.name === 'xmlns' || attribute.name.startsWith('xmlns:')) return false;
  if (attribute.name.startsWith('xml:')) return false; // xml:base would move the references
  // href, xlink:href: a reference into the document, nothing else.
  if (name === 'href' || name.endsWith(':href') || name === 'src') return value.trim().startsWith('#');
  // CSS escapes can spell url( in ways a pattern does not see.
  if (name === 'style' && (value.includes('\\') || value.includes('@'))) return false;
  return localUrlsOnly(value);
}

function copy(source: Element): SVGElement {
  const element = document.createElementNS(SVG_NS, source.localName) as SVGElement;
  for (const attribute of source.attributes) {
    if (!allowed(attribute)) continue;
    if (attribute.namespaceURI === XLINK_NS) element.setAttributeNS(XLINK_NS, attribute.name, attribute.value);
    else if (!attribute.name.includes(':')) element.setAttribute(attribute.name, attribute.value);
  }
  for (const child of source.childNodes) {
    if (child.nodeType === Node.TEXT_NODE) element.append(child.textContent ?? '');
    else if (child.nodeType === Node.ELEMENT_NODE && isDrawing(child as Element)) element.append(copy(child as Element));
  }
  return element;
}

const isDrawing = (element: Element) =>
  (element.namespaceURI === SVG_NS || element.namespaceURI === null) && ELEMENTS.has(element.localName);

/** The drawing in `text`, ready to insert; null when it is not an SVG document. */
export function sanitizeSvg(text: string): SVGSVGElement | null {
  const parsed = new DOMParser().parseFromString(text, 'image/svg+xml');
  const root = parsed.documentElement;
  if (!root || root.localName !== 'svg' || !isDrawing(root) || parsed.getElementsByTagName('parsererror').length) {
    return null;
  }
  return copy(root) as SVGSVGElement;
}
