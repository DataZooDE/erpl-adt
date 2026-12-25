// An SVG that came as text from a server, rebuilt node by node from allow lists of elements,
// attributes and style properties: what survives draws, and can neither run nor load anything. The result is a DOM
// node to insert; the text itself must never reach innerHTML or unsafeHTML.

const SVG_NS = 'http://www.w3.org/2000/svg';
const XLINK_NS = 'http://www.w3.org/1999/xlink';

// No script, foreignObject, style, image, use, a or animation: none is needed to draw a diagram.
const ELEMENTS = new Set([
  'svg', 'g', 'defs', 'desc', 'title', 'rect', 'circle', 'ellipse', 'line', 'polyline', 'polygon', 'path',
  'text', 'tspan', 'marker', 'linearGradient', 'radialGradient', 'stop', 'clipPath', 'pattern', 'mask',
]);

const words = (list: string) => new Set(list.split(' '));

// What draws. Matched by local name, lower-cased; data-* and aria-* pass besides.
const ATTRIBUTES = words(
  'id class role x y x1 y1 x2 y2 dx dy cx cy r rx ry width height viewbox preserveaspectratio d points ' +
  'transform fill fill-opacity fill-rule stroke stroke-width stroke-opacity stroke-dasharray stroke-dashoffset ' +
  'stroke-linecap stroke-linejoin stroke-miterlimit paint-order opacity color visibility display pointer-events ' +
  'font-family font-size font-weight font-style letter-spacing text-anchor dominant-baseline alignment-baseline ' +
  'marker-start marker-mid marker-end markerwidth markerheight markerunits refx refy orient offset stop-color ' +
  'stop-opacity gradientunits gradienttransform patternunits patterncontentunits patterntransform ' +
  'clip-path clip-rule clippathunits mask maskunits maskcontentunits vector-effect style href',
);

// Inline style may paint and set type; it may not place, size or layer anything.
const PROPERTIES = words(
  'fill fill-opacity stroke stroke-width stroke-opacity stroke-dasharray stroke-linecap stroke-linejoin opacity ' +
  'color font-family font-size font-weight font-style letter-spacing text-anchor dominant-baseline ' +
  'pointer-events stop-color stop-opacity',
);

/**
 * False for a value that could load something: CSS escapes spell anything, the image functions take
 * a bare address, and url() may only point into the document itself.
 */
const harmless = (value: string): boolean =>
  !value.includes('\\') && !/image-set|image\s*\(|cross-fade|url\s*\((?!\s*["']?\s*#)/i.test(value);

/** The declarations of a style that may stay. */
const style = (value: string): string =>
  value
    .split(';')
    .filter((declaration) => PROPERTIES.has(declaration.split(':')[0]!.trim().toLowerCase()))
    .join(';')
    .trim();

/** The value to keep, or null. */
function kept(attribute: Attr): string | null {
  const name = attribute.localName.toLowerCase();
  const value = attribute.value;
  // xml:base would move the references; namespace declarations are the serializer's business.
  if (attribute.name === 'xmlns' || /^(xmlns|xml):/.test(attribute.name)) return null;
  if (!ATTRIBUTES.has(name) && !/^(data|aria)-/.test(name)) return null;
  if (!harmless(value)) return null;
  // href, xlink:href: a reference into the document, nothing else.
  if (name === 'href') return value.trim().startsWith('#') ? value : null;
  return name === 'style' ? style(value) || null : value;
}

function copy(source: Element): SVGElement {
  const element = document.createElementNS(SVG_NS, source.localName) as SVGElement;
  for (const attribute of source.attributes) {
    const value = kept(attribute);
    if (value === null) continue;
    if (attribute.namespaceURI === XLINK_NS) element.setAttributeNS(XLINK_NS, attribute.name, value);
    else if (!attribute.name.includes(':')) element.setAttribute(attribute.name, value);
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
