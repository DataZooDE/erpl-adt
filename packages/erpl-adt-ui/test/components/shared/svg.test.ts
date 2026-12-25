// The server's SVG is text from outside: only drawing may survive.
import { describe, expect, it } from 'vitest';

import { sanitizeSvg } from '../../../src/components/shared/svg';
import { fixture } from '../../support/replay';

const NS = 'xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink"';
const svg = (body: string, attributes = '') => `<svg ${NS} viewBox="0 0 10 10" ${attributes}>${body}</svg>`;

const all = (root: Element) => [root, ...root.querySelectorAll('*')];
const names = (root: Element) => all(root).map((e) => e.localName);
const attributes = (root: Element) => all(root).flatMap((e) => [...e.attributes].map((a) => [a.name, a.value] as const));

describe('sanitizeSvg', () => {
  it('drops scripts, foreign content and everything it does not know', () => {
    const clean = sanitizeSvg(svg(
      `<script>alert(1)</script>
       <foreignObject><body xmlns="http://www.w3.org/1999/xhtml"><img src="x" onerror="alert(1)"/></body></foreignObject>
       <image href="https://evil.example/x.png"/><a href="javascript:alert(1)"><rect/></a>
       <use href="#a"/><set attributeName="href" to="javascript:alert(1)"/><animate/>
       <style>@import url(https://evil.example/a.css);</style>
       <script xmlns="http://www.w3.org/1999/xhtml">alert(2)</script>
       <rect width="1" height="1"/>`,
    ))!;
    expect(names(clean)).toEqual(['svg', 'rect']);
    expect(clean.textContent).not.toContain('alert');
  });

  it('drops event handlers, on the root as well', () => {
    const clean = sanitizeSvg(svg('<rect onclick="a()" ONLOAD="b()" onmouseover="c()" width="1"/>', 'onload="d()"'))!;
    expect(attributes(clean).filter(([name]) => name.toLowerCase().startsWith('on'))).toEqual([]);
    expect(clean.querySelector('rect')!.getAttribute('width')).toBe('1');
  });

  it('keeps only references into the document itself', () => {
    const clean = sanitizeSvg(svg(
      `<defs><linearGradient id="g" href="https://evil.example/g"/><linearGradient id="h" xlink:href="#g"/></defs>
       <rect id="r1" fill="url(#g)" href="//evil.example"/>
       <rect id="r2" fill="url(https://evil.example/p)" stroke="URL( 'data:image/svg+xml,x' )"/>
       <rect id="r3" style="fill:url(//evil.example)" />
       <rect id="r4" style="fill:\\75rl(//evil.example)" xml:base="https://evil.example/"/>
       <rect id="r5" style="fill:red" fill="url( '#g' )"/>`,
    ))!;
    const of = (id: string) => clean.querySelector(`#${id}`)!;
    expect(of('g').getAttribute('href')).toBeNull();
    expect(of('h').getAttribute('xlink:href')).toBe('#g');
    expect(of('r1').getAttribute('fill')).toBe('url(#g)');
    expect(of('r1').getAttribute('href')).toBeNull();
    expect(of('r2').getAttribute('fill')).toBeNull();
    expect(of('r2').getAttribute('stroke')).toBeNull();
    expect(of('r3').getAttribute('style')).toBeNull();
    expect(of('r4').getAttribute('style')).toBeNull();
    expect(of('r4').getAttribute('xml:base')).toBeNull();
    expect(of('r5').getAttribute('style')).toBe('fill:red');
    expect(attributes(clean).filter(([, value]) => value.includes('evil'))).toEqual([]);
  });

  it('keeps drawing attributes and style properties only', () => {
    const clean = sanitizeSvg(svg(
      `<rect id="r" width="1" tabindex="1" autofocus="" class="c" data-node="n" made-up="1"
         style="fill:red; position:fixed; inset:0; z-index:2147483647; stroke-width:2; background-image:none"/>`,
      `style="background-image:image-set('https://evil.example/p' 1x);position:fixed;inset:0"`,
    ))!;
    const rect = clean.querySelector('#r')!;
    expect([...rect.attributes].map((a) => a.name).sort()).toEqual(['class', 'data-node', 'id', 'style', 'width']);
    expect(rect.getAttribute('style')).toBe('fill:red; stroke-width:2');
    expect(clean.getAttribute('style')).toBeNull();
  });

  it('refuses what can load or be escaped, in every value', () => {
    for (const value of [
      "image-set('https://evil.example/p' 1x)", "-webkit-image-set('//evil.example/p')", "image('//evil.example/p')",
      "cross-fade(url(#a), 'x')", '\\75rl(//evil.example/p)', 'url(//evil.example/p)',
    ]) {
      const quoted = value.replaceAll('"', '&quot;');
      const clean = sanitizeSvg(svg(
        `<rect id="r" fill="${quoted}" stroke="${quoted}" style="fill:${quoted}" data-x="${quoted}" class="${quoted}"/>`,
      ))!;
      expect([...clean.querySelector('#r')!.attributes].map((a) => a.name), value).toEqual(['id']);
    }
  });

  it('leaves the drawing the server makes as it was', () => {
    const { calls } = fixture<{ calls: { structuredContent: { svg: string } }[] }>(
      'c4_diagram_zsdc01_both.payload.json');
    const drawn = calls[0]!.structuredContent.svg;
    const names = (root: Element) => all(root).flatMap((e) => [...e.attributes].map((a) => a.name))
      .filter((name) => !name.startsWith('xmlns'));
    const source = new DOMParser().parseFromString(drawn, 'image/svg+xml').documentElement;
    expect(names(sanitizeSvg(drawn)!)).toEqual(names(source));
  });

  it('returns nothing for what is not an SVG document', () => {
    for (const text of ['', '<div onclick="x()">hi</div>', '<html><svg/></html>', 'not markup']) {
      expect(sanitizeSvg(text)).toBeNull();
    }
  });

  it('keeps the drawing of the extension: nodes, edges, labels and their marks', () => {
    const payload = fixture<{ calls: { structuredContent: { svg: string; nodes: { id: string }[] } }[] }>(
      'x_graph_both_zsdr01.payload.json',
    );
    const { svg: text, nodes } = payload.calls[0]!.structuredContent;
    const source = new DOMParser().parseFromString(text, 'image/svg+xml').documentElement;
    const clean = sanitizeSvg(text)!;
    expect(all(clean).length).toBe(all(source).length);
    // The namespace is implied by the node, not an attribute of the copy.
    expect(attributes(clean)).toEqual(attributes(source).filter(([name]) => name !== 'xmlns'));
    expect([...clean.querySelectorAll('rect[data-node]')].map((r) => r.getAttribute('data-node')).sort()).toEqual(
      nodes.map((n) => n.id).sort(),
    );
    expect(clean.namespaceURI).toBe('http://www.w3.org/2000/svg');
  });
});
