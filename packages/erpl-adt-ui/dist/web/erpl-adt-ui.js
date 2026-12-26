var bi=Object.defineProperty;var vi=Object.getOwnPropertyDescriptor;var p=(t,r,e,n)=>{for(var i=n>1?void 0:n?vi(r,e):r,s=t.length-1,o;s>=0;s--)(o=t[s])&&(i=(n?o(r,e,i):o(i))||i);return n&&i&&bi(r,e,i),i};var pt=globalThis,ut=pt.ShadowRoot&&(pt.ShadyCSS===void 0||pt.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,qt=Symbol(),yr=new WeakMap,Qe=class{constructor(r,e,n){if(this._$cssResult$=!0,n!==qt)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=r,this.t=e}get styleSheet(){let r=this.o,e=this.t;if(ut&&r===void 0){let n=e!==void 0&&e.length===1;n&&(r=yr.get(e)),r===void 0&&((this.o=r=new CSSStyleSheet).replaceSync(this.cssText),n&&yr.set(e,r))}return r}toString(){return this.cssText}},wr=t=>new Qe(typeof t=="string"?t:t+"",void 0,qt),_=(t,...r)=>{let e=t.length===1?t[0]:r.reduce((n,i,s)=>n+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(i)+t[s+1],t[0]);return new Qe(e,t,qt)},xr=(t,r)=>{if(ut)t.adoptedStyleSheets=r.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of r){let n=document.createElement("style"),i=pt.litNonce;i!==void 0&&n.setAttribute("nonce",i),n.textContent=e.cssText,t.appendChild(n)}},Ht=ut?t=>t:t=>t instanceof CSSStyleSheet?(r=>{let e="";for(let n of r.cssRules)e+=n.cssText;return wr(e)})(t):t;var{is:yi,defineProperty:wi,getOwnPropertyDescriptor:xi,getOwnPropertyNames:$i,getOwnPropertySymbols:ki,getPrototypeOf:_i}=Object,mt=globalThis,$r=mt.trustedTypes,Ci=$r?$r.emptyScript:"",Ti=mt.reactiveElementPolyfillSupport,Ye=(t,r)=>t,Ze={toAttribute(t,r){switch(r){case Boolean:t=t?Ci:null;break;case Object:case Array:t=t==null?t:JSON.stringify(t)}return t},fromAttribute(t,r){let e=t;switch(r){case Boolean:e=t!==null;break;case Number:e=t===null?null:Number(t);break;case Object:case Array:try{e=JSON.parse(t)}catch{e=null}}return e}},ht=(t,r)=>!yi(t,r),kr={attribute:!0,type:String,converter:Ze,reflect:!1,useDefault:!1,hasChanged:ht};Symbol.metadata??=Symbol("metadata"),mt.litPropertyMetadata??=new WeakMap;var ne=class extends HTMLElement{static addInitializer(r){this._$Ei(),(this.l??=[]).push(r)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(r,e=kr){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(r)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(r,e),!e.noAccessor){let n=Symbol(),i=this.getPropertyDescriptor(r,n,e);i!==void 0&&wi(this.prototype,r,i)}}static getPropertyDescriptor(r,e,n){let{get:i,set:s}=xi(this.prototype,r)??{get(){return this[e]},set(o){this[e]=o}};return{get:i,set(o){let l=i?.call(this);s?.call(this,o),this.requestUpdate(r,l,n)},configurable:!0,enumerable:!0}}static getPropertyOptions(r){return this.elementProperties.get(r)??kr}static _$Ei(){if(this.hasOwnProperty(Ye("elementProperties")))return;let r=_i(this);r.finalize(),r.l!==void 0&&(this.l=[...r.l]),this.elementProperties=new Map(r.elementProperties)}static finalize(){if(this.hasOwnProperty(Ye("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(Ye("properties"))){let e=this.properties,n=[...$i(e),...ki(e)];for(let i of n)this.createProperty(i,e[i])}let r=this[Symbol.metadata];if(r!==null){let e=litPropertyMetadata.get(r);if(e!==void 0)for(let[n,i]of e)this.elementProperties.set(n,i)}this._$Eh=new Map;for(let[e,n]of this.elementProperties){let i=this._$Eu(e,n);i!==void 0&&this._$Eh.set(i,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(r){let e=[];if(Array.isArray(r)){let n=new Set(r.flat(1/0).reverse());for(let i of n)e.unshift(Ht(i))}else r!==void 0&&e.push(Ht(r));return e}static _$Eu(r,e){let n=e.attribute;return n===!1?void 0:typeof n=="string"?n:typeof r=="string"?r.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(r=>this.enableUpdating=r),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(r=>r(this))}addController(r){(this._$EO??=new Set).add(r),this.renderRoot!==void 0&&this.isConnected&&r.hostConnected?.()}removeController(r){this._$EO?.delete(r)}_$E_(){let r=new Map,e=this.constructor.elementProperties;for(let n of e.keys())this.hasOwnProperty(n)&&(r.set(n,this[n]),delete this[n]);r.size>0&&(this._$Ep=r)}createRenderRoot(){let r=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return xr(r,this.constructor.elementStyles),r}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(r=>r.hostConnected?.())}enableUpdating(r){}disconnectedCallback(){this._$EO?.forEach(r=>r.hostDisconnected?.())}attributeChangedCallback(r,e,n){this._$AK(r,n)}_$ET(r,e){let n=this.constructor.elementProperties.get(r),i=this.constructor._$Eu(r,n);if(i!==void 0&&n.reflect===!0){let s=(n.converter?.toAttribute!==void 0?n.converter:Ze).toAttribute(e,n.type);this._$Em=r,s==null?this.removeAttribute(i):this.setAttribute(i,s),this._$Em=null}}_$AK(r,e){let n=this.constructor,i=n._$Eh.get(r);if(i!==void 0&&this._$Em!==i){let s=n.getPropertyOptions(i),o=typeof s.converter=="function"?{fromAttribute:s.converter}:s.converter?.fromAttribute!==void 0?s.converter:Ze;this._$Em=i;let l=o.fromAttribute(e,s.type);this[i]=l??this._$Ej?.get(i)??l,this._$Em=null}}requestUpdate(r,e,n,i=!1,s){if(r!==void 0){let o=this.constructor;if(i===!1&&(s=this[r]),n??=o.getPropertyOptions(r),!((n.hasChanged??ht)(s,e)||n.useDefault&&n.reflect&&s===this._$Ej?.get(r)&&!this.hasAttribute(o._$Eu(r,n))))return;this.C(r,e,n)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(r,e,{useDefault:n,reflect:i,wrapped:s},o){n&&!(this._$Ej??=new Map).has(r)&&(this._$Ej.set(r,o??e??this[r]),s!==!0||o!==void 0)||(this._$AL.has(r)||(this.hasUpdated||n||(e=void 0),this._$AL.set(r,e)),i===!0&&this._$Em!==r&&(this._$Eq??=new Set).add(r))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let r=this.scheduleUpdate();return r!=null&&await r,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[i,s]of this._$Ep)this[i]=s;this._$Ep=void 0}let n=this.constructor.elementProperties;if(n.size>0)for(let[i,s]of n){let{wrapped:o}=s,l=this[i];o!==!0||this._$AL.has(i)||l===void 0||this.C(i,void 0,s,l)}}let r=!1,e=this._$AL;try{r=this.shouldUpdate(e),r?(this.willUpdate(e),this._$EO?.forEach(n=>n.hostUpdate?.()),this.update(e)):this._$EM()}catch(n){throw r=!1,this._$EM(),n}r&&this._$AE(e)}willUpdate(r){}_$AE(r){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(r)),this.updated(r)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(r){return!0}update(r){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(r){}firstUpdated(r){}};ne.elementStyles=[],ne.shadowRootOptions={mode:"open"},ne[Ye("elementProperties")]=new Map,ne[Ye("finalized")]=new Map,Ti?.({ReactiveElement:ne}),(mt.reactiveElementVersions??=[]).push("2.1.2");var Jt=globalThis,_r=t=>t,gt=Jt.trustedTypes,Cr=gt?gt.createPolicy("lit-html",{createHTML:t=>t}):void 0,Kt="$lit$",ie=`lit$${Math.random().toFixed(9).slice(2)}$`,Wt="?"+ie,Si=`<${Wt}>`,$e=document,et=()=>$e.createComment(""),tt=t=>t===null||typeof t!="object"&&typeof t!="function",Gt=Array.isArray,Or=t=>Gt(t)||typeof t?.[Symbol.iterator]=="function",Vt=`[ 	
\f\r]`,Xe=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,Tr=/-->/g,Sr=/>/g,we=RegExp(`>|${Vt}(?:([^\\s"'>=/]+)(${Vt}*=${Vt}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),Rr=/'/g,Ar=/"/g,Pr=/^(?:script|style|textarea|title)$/i,Qt=t=>(r,...e)=>({_$litType$:t,strings:r,values:e}),a=Qt(1),nt=Qt(2),xo=Qt(3),q=Symbol.for("lit-noChange"),c=Symbol.for("lit-nothing"),Er=new WeakMap,xe=$e.createTreeWalker($e,129);function Mr(t,r){if(!Gt(t)||!t.hasOwnProperty("raw"))throw Error("invalid template strings array");return Cr!==void 0?Cr.createHTML(r):r}var jr=(t,r)=>{let e=t.length-1,n=[],i,s=r===2?"<svg>":r===3?"<math>":"",o=Xe;for(let l=0;l<e;l++){let d=t[l],m,b,g=-1,h=0;for(;h<d.length&&(o.lastIndex=h,b=o.exec(d),b!==null);)h=o.lastIndex,o===Xe?b[1]==="!--"?o=Tr:b[1]!==void 0?o=Sr:b[2]!==void 0?(Pr.test(b[2])&&(i=RegExp("</"+b[2],"g")),o=we):b[3]!==void 0&&(o=we):o===we?b[0]===">"?(o=i??Xe,g=-1):b[1]===void 0?g=-2:(g=o.lastIndex-b[2].length,m=b[1],o=b[3]===void 0?we:b[3]==='"'?Ar:Rr):o===Ar||o===Rr?o=we:o===Tr||o===Sr?o=Xe:(o=we,i=void 0);let w=o===we&&t[l+1].startsWith("/>")?" ":"";s+=o===Xe?d+Si:g>=0?(n.push(m),d.slice(0,g)+Kt+d.slice(g)+ie+w):d+ie+(g===-2?l:w)}return[Mr(t,s+(t[e]||"<?>")+(r===2?"</svg>":r===3?"</math>":"")),n]},rt=class t{constructor({strings:r,_$litType$:e},n){let i;this.parts=[];let s=0,o=0,l=r.length-1,d=this.parts,[m,b]=jr(r,e);if(this.el=t.createElement(m,n),xe.currentNode=this.el.content,e===2||e===3){let g=this.el.content.firstChild;g.replaceWith(...g.childNodes)}for(;(i=xe.nextNode())!==null&&d.length<l;){if(i.nodeType===1){if(i.hasAttributes())for(let g of i.getAttributeNames())if(g.endsWith(Kt)){let h=b[o++],w=i.getAttribute(g).split(ie),x=/([.?@])?(.*)/.exec(h);d.push({type:1,index:s,name:x[2],strings:w,ctor:x[1]==="."?bt:x[1]==="?"?vt:x[1]==="@"?yt:_e}),i.removeAttribute(g)}else g.startsWith(ie)&&(d.push({type:6,index:s}),i.removeAttribute(g));if(Pr.test(i.tagName)){let g=i.textContent.split(ie),h=g.length-1;if(h>0){i.textContent=gt?gt.emptyScript:"";for(let w=0;w<h;w++)i.append(g[w],et()),xe.nextNode(),d.push({type:2,index:++s});i.append(g[h],et())}}}else if(i.nodeType===8)if(i.data===Wt)d.push({type:2,index:s});else{let g=-1;for(;(g=i.data.indexOf(ie,g+1))!==-1;)d.push({type:7,index:s}),g+=ie.length-1}s++}}static createElement(r,e){let n=$e.createElement("template");return n.innerHTML=r,n}};function ke(t,r,e=t,n){if(r===q)return r;let i=n!==void 0?e._$Co?.[n]:e._$Cl,s=tt(r)?void 0:r._$litDirective$;return i?.constructor!==s&&(i?._$AO?.(!1),s===void 0?i=void 0:(i=new s(t),i._$AT(t,e,n)),n!==void 0?(e._$Co??=[])[n]=i:e._$Cl=i),i!==void 0&&(r=ke(t,i._$AS(t,r.values),i,n)),r}var ft=class{constructor(r,e){this._$AV=[],this._$AN=void 0,this._$AD=r,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(r){let{el:{content:e},parts:n}=this._$AD,i=(r?.creationScope??$e).importNode(e,!0);xe.currentNode=i;let s=xe.nextNode(),o=0,l=0,d=n[0];for(;d!==void 0;){if(o===d.index){let m;d.type===2?m=new Ne(s,s.nextSibling,this,r):d.type===1?m=new d.ctor(s,d.name,d.strings,this,r):d.type===6&&(m=new wt(s,this,r)),this._$AV.push(m),d=n[++l]}o!==d?.index&&(s=xe.nextNode(),o++)}return xe.currentNode=$e,i}p(r){let e=0;for(let n of this._$AV)n!==void 0&&(n.strings!==void 0?(n._$AI(r,n,e),e+=n.strings.length-2):n._$AI(r[e])),e++}},Ne=class t{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(r,e,n,i){this.type=2,this._$AH=c,this._$AN=void 0,this._$AA=r,this._$AB=e,this._$AM=n,this.options=i,this._$Cv=i?.isConnected??!0}get parentNode(){let r=this._$AA.parentNode,e=this._$AM;return e!==void 0&&r?.nodeType===11&&(r=e.parentNode),r}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(r,e=this){r=ke(this,r,e),tt(r)?r===c||r==null||r===""?(this._$AH!==c&&this._$AR(),this._$AH=c):r!==this._$AH&&r!==q&&this._(r):r._$litType$!==void 0?this.$(r):r.nodeType!==void 0?this.T(r):Or(r)?this.k(r):this._(r)}O(r){return this._$AA.parentNode.insertBefore(r,this._$AB)}T(r){this._$AH!==r&&(this._$AR(),this._$AH=this.O(r))}_(r){this._$AH!==c&&tt(this._$AH)?this._$AA.nextSibling.data=r:this.T($e.createTextNode(r)),this._$AH=r}$(r){let{values:e,_$litType$:n}=r,i=typeof n=="number"?this._$AC(r):(n.el===void 0&&(n.el=rt.createElement(Mr(n.h,n.h[0]),this.options)),n);if(this._$AH?._$AD===i)this._$AH.p(e);else{let s=new ft(i,this),o=s.u(this.options);s.p(e),this.T(o),this._$AH=s}}_$AC(r){let e=Er.get(r.strings);return e===void 0&&Er.set(r.strings,e=new rt(r)),e}k(r){Gt(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,n,i=0;for(let s of r)i===e.length?e.push(n=new t(this.O(et()),this.O(et()),this,this.options)):n=e[i],n._$AI(s),i++;i<e.length&&(this._$AR(n&&n._$AB.nextSibling,i),e.length=i)}_$AR(r=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);r!==this._$AB;){let n=_r(r).nextSibling;_r(r).remove(),r=n}}setConnected(r){this._$AM===void 0&&(this._$Cv=r,this._$AP?.(r))}},_e=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(r,e,n,i,s){this.type=1,this._$AH=c,this._$AN=void 0,this.element=r,this.name=e,this._$AM=i,this.options=s,n.length>2||n[0]!==""||n[1]!==""?(this._$AH=Array(n.length-1).fill(new String),this.strings=n):this._$AH=c}_$AI(r,e=this,n,i){let s=this.strings,o=!1;if(s===void 0)r=ke(this,r,e,0),o=!tt(r)||r!==this._$AH&&r!==q,o&&(this._$AH=r);else{let l=r,d,m;for(r=s[0],d=0;d<s.length-1;d++)m=ke(this,l[n+d],e,d),m===q&&(m=this._$AH[d]),o||=!tt(m)||m!==this._$AH[d],m===c?r=c:r!==c&&(r+=(m??"")+s[d+1]),this._$AH[d]=m}o&&!i&&this.j(r)}j(r){r===c?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,r??"")}},bt=class extends _e{constructor(){super(...arguments),this.type=3}j(r){this.element[this.name]=r===c?void 0:r}},vt=class extends _e{constructor(){super(...arguments),this.type=4}j(r){this.element.toggleAttribute(this.name,!!r&&r!==c)}},yt=class extends _e{constructor(r,e,n,i,s){super(r,e,n,i,s),this.type=5}_$AI(r,e=this){if((r=ke(this,r,e,0)??c)===q)return;let n=this._$AH,i=r===c&&n!==c||r.capture!==n.capture||r.once!==n.once||r.passive!==n.passive,s=r!==c&&(n===c||i);i&&this.element.removeEventListener(this.name,this,n),s&&this.element.addEventListener(this.name,this,r),this._$AH=r}handleEvent(r){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,r):this._$AH.handleEvent(r)}},wt=class{constructor(r,e,n){this.element=r,this.type=6,this._$AN=void 0,this._$AM=e,this.options=n}get _$AU(){return this._$AM._$AU}_$AI(r){ke(this,r)}},Nr={M:Kt,P:ie,A:Wt,C:1,L:jr,R:ft,D:Or,V:ke,I:Ne,H:_e,N:vt,U:yt,B:bt,F:wt},Ri=Jt.litHtmlPolyfillSupport;Ri?.(rt,Ne),(Jt.litHtmlVersions??=[]).push("3.3.3");var Dr=(t,r,e)=>{let n=e?.renderBefore??r,i=n._$litPart$;if(i===void 0){let s=e?.renderBefore??null;n._$litPart$=i=new Ne(r.insertBefore(et(),s),s,void 0,e??{})}return i._$AI(t),i};var Yt=globalThis,k=class extends ne{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let r=super.createRenderRoot();return this.renderOptions.renderBefore??=r.firstChild,r}update(r){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(r),this._$Do=Dr(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return q}};k._$litElement$=!0,k.finalized=!0,Yt.litElementHydrateSupport?.({LitElement:k});var Ai=Yt.litElementPolyfillSupport;Ai?.({LitElement:k});(Yt.litElementVersions??=[]).push("4.2.2");var C=t=>(r,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(t,r)}):customElements.define(t,r)};var Ei={attribute:!0,type:String,converter:Ze,reflect:!1,hasChanged:ht},Oi=(t=Ei,r,e)=>{let{kind:n,metadata:i}=e,s=globalThis.litPropertyMetadata.get(i);if(s===void 0&&globalThis.litPropertyMetadata.set(i,s=new Map),n==="setter"&&((t=Object.create(t)).wrapped=!0),s.set(e.name,t),n==="accessor"){let{name:o}=e;return{set(l){let d=r.get.call(this);r.set.call(this,l),this.requestUpdate(o,d,t,!0,l)},init(l){return l!==void 0&&this.C(o,void 0,t,l),l}}}if(n==="setter"){let{name:o}=e;return function(l){let d=this[o];r.call(this,l),this.requestUpdate(o,d,t,!0,l)}}throw Error("Unsupported decorator location: "+n)};function y(t){return(r,e)=>typeof e=="object"?Oi(t,r,e):((n,i,s)=>{let o=i.hasOwnProperty(s);return i.constructor.createProperty(s,n),o?Object.getOwnPropertyDescriptor(i,s):void 0})(t,r,e)}function v(t){return y({...t,state:!0,attribute:!1})}var Ce=(t,r,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof r!="object"&&Object.defineProperty(t,r,e),e);function Lr(t,r){return(e,n,i)=>{let s=o=>o.renderRoot?.querySelector(t)??null;if(r){let{get:o,set:l}=typeof n=="object"?e:i??(()=>{let d=Symbol();return{get(){return this[d]},set(m){this[d]=m}}})();return Ce(e,n,{get(){let d=o.call(this);return d===void 0&&(d=s(this),(d!==null||this.hasUpdated)&&l.call(this,d)),d}})}return Ce(e,n,{get(){return s(this)}})}}var T=_`
  :host {
    display: block;
    box-sizing: border-box;
    font-family: var(--font-sans);
    font-size: var(--text-body-size);
    line-height: 1.45;
    color: var(--ink);
  }
  *, *::before, *::after { box-sizing: border-box; }
  /* Scroll bars in the colours of the scheme, not the browser's light ones. */
  * { scrollbar-color: var(--line-strong) transparent; }
  [hidden] { display: none !important; }
  h1, h2, h3, p { margin: 0; }
  a { color: var(--primary); text-decoration: none; }
  a:hover { text-decoration: underline; }
  :focus-visible { outline: 2px solid var(--primary); outline-offset: -2px; }
  /* Inside an accent fill an accent ring would not show. */
  .primary:focus-visible { outline-offset: 2px; }
  .mono { font-family: var(--font-mono); font-size: var(--text-mono-size); }
  .muted { color: var(--ink-muted); }
  .meta { font-size: var(--text-meta-size); color: var(--ink-subtle); }
`,Q=_`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var Te=class extends k{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};Te.styles=[T,Q,_`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],p([y()],Te.prototype,"text",2),p([y({type:Boolean,reflect:!0,attribute:"on-sidebar"})],Te.prototype,"onSidebar",2),Te=p([C("erpl-section-label")],Te);var de=class extends Event{constructor(r,e,n,i){super("context-request",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e,this.callback=n,this.subscribe=i??!1}};var De=class{constructor(r,e,n,i){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(s,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=s,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(s,o)),this.unsubscribe=o},this.host=r,e.context!==void 0){let s=e;this.context=s.context,this.callback=s.callback,this.subscribe=s.subscribe??!1}else this.context=e,this.callback=n,this.subscribe=i??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new de(this.context,this.host,this.t,this.subscribe))}};var xt=class{get value(){return this.o}set value(r){this.setValue(r)}setValue(r,e=!1){let n=e||!Object.is(r,this.o);this.o=r,n&&this.updateObservers()}constructor(r){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:n}]of this.subscriptions)e(this.o,n)},r!==void 0&&(this.value=r)}addCallback(r,e,n){if(!n)return void r(this.value);this.subscriptions.has(r)||this.subscriptions.set(r,{disposer:()=>{this.subscriptions.delete(r)},consumerHost:e});let{disposer:i}=this.subscriptions.get(r);r(this.value,i)}clearCallbacks(){this.subscriptions.clear()}};var Zt=class extends Event{constructor(r,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e}},Le=class extends xt{constructor(r,e,n){super(e.context!==void 0?e.initialValue:n),this.onContextRequest=i=>{if(i.context!==this.context)return;let s=i.contextTarget??i.composedPath()[0];s!==this.host&&(i.stopPropagation(),this.addCallback(i.callback,s,i.subscribe))},this.onProviderRequest=i=>{if(i.context!==this.context||(i.contextTarget??i.composedPath()[0])===this.host)return;let s=new Set;for(let[o,{consumerHost:l}]of this.subscriptions)s.has(o)||(s.add(o),l.dispatchEvent(new de(this.context,l,o,!0)));i.stopPropagation()},this.host=r,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new Zt(this.context,this.host))}};function Xt({context:t}){return(r,e)=>{let n=new WeakMap;if(typeof e=="object")return{get(){return r.get.call(this)},set(i){return n.get(this).setValue(i),r.set.call(this,i)},init(i){return n.set(this,new Le(this,{context:t,initialValue:i})),i}};{r.constructor.addInitializer((o=>{n.set(o,new Le(o,{context:t}))}));let i=Object.getOwnPropertyDescriptor(r,e),s;if(i===void 0){let o=new WeakMap;s={get(){return o.get(this)},set(l){n.get(this).setValue(l),o.set(this,l)},configurable:!0,enumerable:!0}}else{let o=i.set;s={...i,set(l){n.get(this).setValue(l),o?.call(this,l)}}}return void Object.defineProperty(r,e,s)}}}function O({context:t,subscribe:r}){return(e,n)=>{typeof n=="object"?n.addInitializer((function(){new De(this,{context:t,callback:i=>{e.set.call(this,i)},subscribe:r})})):e.constructor.addInitializer((i=>{new De(i,{context:t,callback:s=>{i[n]=s},subscribe:r})}))}}var ce=["used-by","depends-on","upstream","downstream","lineage","drivers"],tr=["graph","table"],er={name:"discover"};function Mi(t){let[r="",e=""]=t.split("?",2),n=new URLSearchParams(e),i;try{i=r.split("/").filter(Boolean).map(decodeURIComponent)}catch{return er}let[s,o,l]=i;if(i.length===0){let d=n.get("domain");return d?{name:"discover",domain:d}:er}if(s==="admin"&&i.length===2&&o==="sync")return{name:o};if(s==="admin"&&i.length===2&&o==="feed"){let d=n.get("entity");return d?{name:o,entity:d}:{name:o}}if(s==="curate"&&o&&i.length===2)return{name:"curate",id:o};if(s==="entity"&&o&&i.length===2)return{name:"entity",id:o};if(s==="entity"&&o&&i.length===3&&l==="relate"){let d=ce.find(b=>b===n.get("lens")),m=tr.find(b=>b===n.get("view"));return{name:"relate",id:o,...d&&{lens:d},...m&&{view:m}}}return er}function N(t){switch(t.name){case"discover":return t.domain?`/?${new URLSearchParams({domain:t.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(t.id)}`;case"relate":{let r=new URLSearchParams({...t.lens&&{lens:t.lens},...t.view&&{view:t.view}}).toString();return`/entity/${encodeURIComponent(t.id)}/relate${r&&`?${r}`}`}case"curate":return`/curate/${encodeURIComponent(t.id)}`;case"sync":return"/admin/sync";case"feed":return t.entity?`/admin/feed?${new URLSearchParams({entity:t.entity})}`:"/admin/feed"}}var Ir=t=>{let r=t?.erpl;return typeof r=="number"?r:void 0},$t=class{constructor(r=window){this.win=r;this.listeners=new Set;this.confirmed=!1;this.onPopState=r=>{let e=Ir(r.state);if(this.undoing){let{then:d}=this.undoing;this.undoing=void 0,d?.();return}let n=this.address(),i=e===void 0?0:e-this.at,s=this.confirmed;this.confirmed=!1;let o=()=>{this.confirmed=!0,this.win.history.go(i)};!s&&this.blocks?.(n,()=>{i?this.undoing?this.undoing.then=o:o():this.navigate(n)})?i?(this.undoing={},this.win.history.go(-i)):this.write("pushState",++this.at,N(this.current)):(this.at=e??this.at,this.show(n))};this.current=this.address();let e=Ir(r.history.state);this.at=e??0,e===void 0&&this.write("replaceState",this.at),r.addEventListener("popstate",this.onPopState)}guard(r){this.blocks=r}write(r,e,n){let i={...this.win.history.state,erpl:e};this.win.history[r](i,"",n)}get route(){return this.current}navigate(r,{replace:e=!1}={}){e||(this.at+=1),this.write(e?"replaceState":"pushState",this.at,N(r)),this.show(r)}subscribe(r){return this.listeners.add(r),()=>this.listeners.delete(r)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return Mi(this.win.location.pathname+this.win.location.search)}show(r){this.current=r;for(let e of this.listeners)e(r)}};var ji=/^(\d{4}-\d\d-\d\d)[ T](\d\d:\d\d(?::\d\d(?:\.\d+)?)?)Z?$/;function Se(t){let r=ji.exec(t??"");if(!r)return null;let e=new Date(`${r[1]}T${r[2].slice(0,8)}Z`);return Number.isNaN(e.getTime())?null:e}var kt=t=>String(t).padStart(2,"0");function Ni(t){return new Intl.DateTimeFormat("en-GB",{timeZoneName:"short"}).formatToParts(t).find(e=>e.type==="timeZoneName")?.value??""}function it(t){let r=Se(t);return r?`${kt(r.getHours())}:${kt(r.getMinutes())} ${Ni(r)}`:t??""}function se(t){let r=Se(t);return r?`${`${r.getFullYear()}-${kt(r.getMonth()+1)}-${kt(r.getDate())}`} ${it(t)}`:t??""}function _t(t,r){let e=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate()),n=Math.round((e(r)-e(t))/864e5);return n===0?"today":n===1?"yesterday":n>1&&n<=7?`${n} days ago`:new Date(e(t)).toISOString().slice(0,10)}function Br(t){return["changed","added","removed","unchanged"].filter(e=>(t[e]??0)>0).map(e=>`${t[e]} ${e}`).join(" · ")||"No changes"}var Di={uses:"uses",uses_iobj:"uses",unit_of:"Unit",exception_ref:"Exception aggregation reference",hcpr_input:"Input",reference:"Reference characteristic",noncumulative_flow:"Non-cumulative flow",trfn_lookup:"Lookup",lineage:"Data flow",xref:"Cross-reference","elem-provider":"Query provider",fk:"Foreign key"};function zr(t){let r=t.replace(/[_-]+/g," ");return Di[t]??r.charAt(0).toUpperCase()+r.slice(1)}var rr="erpl-navigate";function V(t,r){t.dispatchEvent(new CustomEvent(rr,{detail:{route:r},bubbles:!0,composed:!0}))}function L(t,r,e){r.button!==0||r.metaKey||r.ctrlKey||r.shiftKey||r.altKey||(r.preventDefault(),V(t,e))}var E=Symbol.for("erpl-adt-transport");var Li=["ABAP","DDIC","CDS","BW"],Ii=t=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${nt`<path d=${t} />`}</svg>`,nr={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},Y=class extends k{constructor(){super(...arguments);this.route={name:"discover"};this.failure="";this.request=0;this.onFocus=()=>void this.load()}connectedCallback(){super.connectedCallback(),window.addEventListener("focus",this.onFocus)}disconnectedCallback(){window.removeEventListener("focus",this.onFocus),super.disconnectedCallback()}updated(e){e.has("transport")&&(this.stats=void 0,this.types=void 0,this.failure=""),(e.has("transport")||e.has("route"))&&this.load()}async load(){let e=this.transport,n=++this.request;if(e)try{let[i,s]=await Promise.all([e.stats(),e.objectTypes()]);if(n!==this.request)return;this.stats=i,this.types=s,this.failure=""}catch(i){if(n!==this.request)return;this.failure=i instanceof Error?i.message:String(i)}}render(){let{route:e,stats:n}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${nt`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:nr.discover,current:e.name==="entity"||e.name==="discover"&&!e.domain,count:n?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:nr.sync,current:e.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:nr.feed,current:e.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${Li.map(i=>{let s=this.count(i);return this.link({name:"discover",domain:i},i,{current:e.name==="discover"&&e.domain===i,count:s,empty:s===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(n=>n.domain===e).reduce((n,i)=>n+i.count,0)}link(e,n,i){return a`<a
      href=${N(e)}
      class=${i.empty?"empty":""}
      aria-current=${i.current?"page":c}
      @click=${s=>L(this,s,e)}
    >
      ${i.icon?Ii(i.icon):c}
      <span class="label">${n}</span>
      ${i.count===void 0?c:a`<span class="count">${i.count}</span>`}
      ${i.extra??c}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return c;let n=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${n} title=${n}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return c;let{systemSid:e,systemSids:n,schemaVersion:i,cacheSyncedAt:s}=this.stats,o=[e??(n.length>1?`${n.length} systems`:""),i?`schema v${i}`:"",s?`synced ${it(s)}`:""].filter(Boolean);return o.length===0?c:a`<footer title=${s?se(s):c}>${o.join(" · ")}</footer>`}};Y.styles=[T,_`
      :host {
        display: flex;
        flex-direction: column;
        min-height: 0;
        background: var(--sidebar-bg);
        overflow: hidden;
        user-select: none;
      }
      .brand {
        display: flex;
        align-items: center;
        gap: var(--space-xs);
        padding: var(--space-md) var(--space-md) var(--space-sm);
        font-size: var(--text-page-title-size);
        font-weight: var(--text-entity-title-weight);
      }
      .mark { width: 26px; height: 26px; flex-shrink: 0; }
      .mark rect { fill: var(--primary); }
      .mark path { stroke: var(--on-primary); stroke-width: 1.5; stroke-linecap: round; fill: none; }
      nav { flex: 1; overflow-y: auto; padding: var(--space-xxs) var(--space-sm); }
      section { margin-bottom: var(--space-lg); }
      erpl-section-label { padding: 0 var(--space-xs) var(--space-xs); }
      a {
        display: flex;
        align-items: center;
        gap: var(--space-xs);
        min-height: 30px;
        padding: var(--space-xxs) var(--space-xs);
        border-radius: var(--radius-sm);
        color: var(--ink);
        font-weight: 500;
      }
      a:hover { background: var(--line); text-decoration: none; }
      a[aria-current="page"] { background: var(--primary-nav); color: var(--primary); font-weight: 600; }
      a.empty { color: var(--ink-subtle-on-sidebar); }
      /* Subtle ink is too faint on the hover tint. */
      a:hover, a:hover .count { color: var(--ink-muted); }
      a:not(.empty):hover { color: var(--ink); }
      .icon {
        width: 16px;
        height: 16px;
        flex-shrink: 0;
        fill: none;
        stroke: currentColor;
        stroke-width: 1.4;
        stroke-linecap: round;
        stroke-linejoin: round;
      }
      .label { flex: 1; }
      .count {
        font-size: var(--text-meta-size);
        font-variant-numeric: tabular-nums;
        color: var(--ink-subtle-on-sidebar);
      }
      a[aria-current="page"], a[aria-current="page"]:hover { color: var(--primary); }
      a[aria-current="page"] .count { color: inherit; }
      .alert { width: 7px; height: 7px; border-radius: 50%; background: var(--warning-dot); }
      footer {
        padding: var(--space-sm) var(--space-md);
        border-top: 1px solid var(--line);
        font-size: var(--text-meta-size);
        font-variant-numeric: tabular-nums;
        color: var(--ink-subtle-on-sidebar);
      }
      @media (max-width: 899px) {
        :host { flex-direction: row; flex-wrap: wrap; align-items: center; border-right: 0;
          border-bottom: 1px solid var(--line); }
        .brand { padding: var(--space-xs) var(--space-sm); }
        nav { display: flex; flex-wrap: wrap; flex: 1; overflow: visible; padding: var(--space-xxs); }
        section { display: flex; flex-wrap: wrap; margin: 0; }
        erpl-section-label, footer { display: none; }
        a.empty { display: none; }
      }
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],Y.prototype,"transport",2),p([y({attribute:!1})],Y.prototype,"route",2),p([v()],Y.prototype,"stats",2),p([v()],Y.prototype,"types",2),p([v()],Y.prototype,"failure",2),Y=p([C("erpl-sidebar")],Y);var st="erpl-adt-ui.";function at(t,r,e){return Math.round(Math.max(r,Math.min(t,e)))}function ot(t,r){try{return t(r??globalThis.localStorage)}catch{return}}function Bi(t,r){let e=ot(n=>n.getItem(st+t),r);return e&&/^[1-9]\d{0,4}$/.test(e)?Number(e):void 0}var zi={ArrowLeft:"ArrowRight",ArrowRight:"ArrowLeft",ArrowDown:"ArrowUp"};function Fr(t,{shift:r,grows:e,size:n,min:i,max:s}){if(t==="Home")return i;if(t==="End")return at(s,i,s);let o=r?50:10;if(t===e)return at(n+o,i,s);if(t===zi[e])return at(n-o,i,s)}var oe=class{constructor(r){this.spec=r;this.listeners=new Set;this.wanted=Bi(r.name),this.collapsed=ot(e=>e.getItem(`${st}collapsed.${r.name}`))==="1"}subscribe(r){return this.listeners.add(r),()=>this.listeners.delete(r)}changed(){for(let r of this.listeners)r()}get min(){return this.spec.min}get max(){return Math.max(this.spec.min,Math.round(this.spec.max()))}get size(){let r=this.wanted??this.spec.initial;return r===void 0?void 0:at(r,this.min,this.max)}set(r,e=!0){this.wanted=at(r,this.min,this.max),e&&ot(n=>n.setItem(st+this.spec.name,String(this.wanted))),this.changed()}reset(){this.wanted=void 0,ot(r=>r.removeItem(st+this.spec.name)),this.collapse(!1)}collapse(r){this.collapsed=r;let e=`${st}collapsed.${this.spec.name}`;ot(n=>r?n.setItem(e,"1"):n.removeItem(e)),this.changed()}};var J=class extends k{constructor(){super(...arguments);this.label="";this.pane="before";this.collapsible="";this.dragging=!1}connectedCallback(){super.connectedCallback(),this.follow()}disconnectedCallback(){this.unsubscribe?.(),this.unsubscribe=void 0,super.disconnectedCallback()}willUpdate(e){e.has("panel")&&this.follow()}follow(){this.unsubscribe?.(),this.unsubscribe=this.panel?.subscribe(()=>this.requestUpdate())}get grows(){return this.pane==="above"?"ArrowDown":this.pane==="before"?"ArrowRight":"ArrowLeft"}current(){return this.panel?.size??this.now??this.panel?.min??0}at(e){return this.pane==="above"?e.clientY:e.clientX}down(e){if(e.button!==0||!this.panel)return;e.preventDefault(),e.currentTarget.setPointerCapture?.(e.pointerId);let i=this.panel.collapsed?this.panel.min:this.current();this.drag={pointer:e.pointerId,from:this.at(e),size:i,moved:!1},this.dragging=!0}move(e){let n=this.drag;if(!n||e.pointerId!==n.pointer||!this.panel)return;let i=this.at(e)-n.from;!i&&!n.moved||(n.moved=!0,this.panel.collapsed&&this.panel.collapse(!1),this.panel.set(n.size+(this.pane==="after"?-i:i),!1))}up(e){let n=this.drag;!n||e.pointerId!==n.pointer||(this.drag=void 0,this.dragging=!1,n.moved&&this.panel&&this.panel.set(this.current()))}key(e){let n=this.panel;if(!n||e.altKey||e.ctrlKey||e.metaKey)return;if(e.key==="Enter"){e.preventDefault(),n.reset();return}let i=Fr(e.key,{shift:e.shiftKey,grows:this.grows,size:this.current(),min:n.min,max:n.max});i!==void 0&&(e.preventDefault(),n.collapsed?n.collapse(!1):n.set(i))}renderToggle(e){if(!this.collapsible)return c;let n=`${e.collapsed?"Expand":"Collapse"} ${this.collapsible}`,i=this.pane==="before"!==e.collapsed;return a`<button type="button" aria-label=${n} title=${n} aria-expanded=${String(!e.collapsed)}
      @click=${()=>e.collapse(!e.collapsed)}>
      <svg viewBox="0 0 10 10" aria-hidden="true">${nt`<path d=${i?"M6.5 1.5L3 5l3.5 3.5":"M3.5 1.5L7 5L3.5 8.5"} />`}</svg>
    </button>`}render(){let e=this.panel;if(!e)return c;this.toggleAttribute("data-collapsed",e.collapsed);let n=e.collapsed?0:this.current();return a`<div
        class="handle ${this.dragging?"dragging":""}"
        role="separator"
        tabindex="0"
        aria-orientation=${this.pane==="above"?"horizontal":"vertical"}
        aria-label=${this.label}
        aria-valuenow=${n}
        aria-valuemin=${e.min}
        aria-valuemax=${e.max}
        title="Drag to resize, double-click to reset"
        @pointerdown=${this.down}
        @pointermove=${this.move}
        @pointerup=${this.up}
        @pointercancel=${this.up}
        @lostpointercapture=${this.up}
        @dblclick=${()=>e.reset()}
        @keydown=${this.key}
      ></div>
      ${this.renderToggle(e)}`}};J.styles=[T,_`
      :host { position: relative; display: block; width: 1px; min-height: 0; background: var(--line); z-index: 3; }
      :host([pane='above']) { width: auto; height: 9px; background: none; }
      .handle { position: absolute; inset: 0 -4px; cursor: col-resize; touch-action: none; user-select: none; }
      :host([pane='above']) .handle { inset: 0; cursor: row-resize; }
      .handle::before { content: ''; position: absolute; top: 0; bottom: 0; left: 3px; width: 3px; }
      :host([pane='above']) .handle::before { top: 3px; bottom: auto; left: 0; right: 0; width: auto; height: 3px;
        background: var(--line-strong); border-radius: 2px; }
      .handle:hover::before, .handle.dragging::before,
      :host([pane='above']) .handle:hover::before, :host([pane='above']) .handle.dragging::before,
      .handle:focus-visible::before { background: var(--primary); }
      /* Low on the line, out of the way of a grab in its middle. */
      button { position: absolute; bottom: var(--space-md); left: -8px; width: 17px; height: 32px; padding: 0; z-index: 1;
        display: grid; place-items: center; border: 1px solid var(--line-strong); border-radius: var(--radius-xs);
        background: var(--canvas-bg); color: var(--ink-muted); cursor: pointer; }
      button:hover { border-color: var(--primary); color: var(--primary); }
      /* A folded panel leaves its line at the edge of the window: the button stays inside. */
      :host([data-collapsed][pane='after']) button { left: -16px; }
      :host([data-collapsed][pane='before']) button { left: 0; }
      svg { width: 10px; height: 10px; fill: none; stroke: currentColor; stroke-width: 1.8; }
    `],p([y({attribute:!1})],J.prototype,"panel",2),p([y()],J.prototype,"label",2),p([y({reflect:!0})],J.prototype,"pane",2),p([y()],J.prototype,"collapsible",2),p([y({attribute:!1})],J.prototype,"now",2),p([y({attribute:!1})],J.prototype,"limit",2),p([v()],J.prototype,"dragging",2),J=p([C("erpl-splitter")],J);var ae={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},Ie=t=>(...r)=>({_$litDirective$:t,values:r}),pe=class{constructor(r){}get _$AU(){return this._$AM._$AU}_$AT(r,e,n){this._$Ct=r,this._$AM=e,this._$Ci=n}_$AS(r,e){return this.update(r,e)}update(r,e){return this.render(...e)}};var{I:Fi}=Nr,Ur=t=>t;var Hr=t=>t.strings===void 0,qr=()=>document.createComment(""),Be=(t,r,e)=>{let n=t._$AA.parentNode,i=r===void 0?t._$AB:r._$AA;if(e===void 0){let s=n.insertBefore(qr(),i),o=n.insertBefore(qr(),i);e=new Fi(s,o,t,t.options)}else{let s=e._$AB.nextSibling,o=e._$AM,l=o!==t;if(l){let d;e._$AQ?.(t),e._$AM=t,e._$AP!==void 0&&(d=t._$AU)!==o._$AU&&e._$AP(d)}if(s!==i||l){let d=e._$AA;for(;d!==s;){let m=Ur(d).nextSibling;Ur(n).insertBefore(d,i),d=m}}}return e},ue=(t,r,e=t)=>(t._$AI(r,e),t),Ui={},ze=(t,r=Ui)=>t._$AH=r,Vr=t=>t._$AH,Ct=t=>{t._$AR(),t._$AA.remove()};var ir=Ie(class extends pe{constructor(t){if(super(t),t.type!==ae.PROPERTY&&t.type!==ae.ATTRIBUTE&&t.type!==ae.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!Hr(t))throw Error("`live` bindings can only contain a single expression")}render(t){return t}update(t,[r]){if(r===q||r===c)return r;let e=t.element,n=t.name;if(t.type===ae.PROPERTY){if(r===e[n])return q}else if(t.type===ae.BOOLEAN_ATTRIBUTE){if(!!r===e.hasAttribute(n))return q}else if(t.type===ae.ATTRIBUTE&&e.getAttribute(n)===r+"")return q;return ze(t),r}});var Tt="erpl-entity",me="erpl-title";function Re(t,r,e){t.dispatchEvent(new CustomEvent(r,{detail:e,bubbles:!0,composed:!0}))}var he=class extends k{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:c}
      </div>
      <slot name="actions"></slot>
    </div>`}};he.styles=[T,_`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],p([y()],he.prototype,"title",2),p([y()],he.prototype,"subtitle",2),p([y({type:Boolean,reflect:!0})],he.prototype,"entity",2),he=p([C("erpl-page-header")],he);var Fe=class extends k{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};Fe.styles=[T,_`
      :host {
        display: inline-flex;
        align-items: center;
        gap: 6px;
        padding: 2px 9px;
        border: 1px solid var(--line-strong);
        border-radius: 999px;
        background: var(--neutral-soft);
        color: var(--ink-muted);
        font-size: var(--text-meta-size);
        font-weight: 500;
        line-height: 1.5;
        white-space: nowrap;
      }
      .dot { width: 7px; height: 7px; border-radius: 50%; background: var(--ink-subtle); }
      :host([kind="success"]) { background: var(--success-soft); border-color: var(--success-border); color: var(--success); }
      :host([kind="success"]) .dot { background: var(--success-dot); }
      :host([kind="warning"]) { background: var(--warning-soft); border-color: var(--warning-border); color: var(--warning-ink); }
      :host([kind="warning"]) .dot { background: var(--warning-dot); }
      :host([kind="danger"]) { background: var(--danger-soft); border-color: var(--danger-border); color: var(--danger); }
      :host([kind="danger"]) .dot { background: var(--danger); }
      :host([kind="neutral"]) { background: var(--neutral-soft); }
      :host([kind="primary"]) { background: var(--primary-soft); border-color: var(--primary-border); color: var(--primary); }
      :host([kind="primary"]) .dot { background: var(--primary); }
    `],p([y({reflect:!0})],Fe.prototype,"kind",2),Fe=p([C("erpl-pill")],Fe);var St=["Public","Internal","Confidential"],Rt=t=>St.find(r=>r.toLowerCase()===t.toLowerCase())??t;var Z=t=>t instanceof Error?t.message:String(t);var qi=["definition","owner","lob","confidentiality"],Hi=t=>({definition:t.bizDefinition??"",owner:t.bizOwner??"",lob:t.bizLob??"",confidentiality:Rt(t.bizConfidentiality??"")}),K=class extends k{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error="";this.saved=!1;this.onUnload=e=>{this.dirty&&e.preventDefault()}}get dirty(){return!this.saved&&!!this.entity&&Object.keys(this.changes()).length>0}connectedCallback(){super.connectedCallback(),window.addEventListener("beforeunload",this.onUnload)}disconnectedCallback(){window.removeEventListener("beforeunload",this.onUnload),super.disconnectedCallback()}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:n}=this;if(this.entity=void 0,this.saved=!1,this.saving=!1,this.error="",!e||!n)return;let i=()=>e===this.transport&&n===this.entityId;try{let s=await e.getEntity(n);if(!i())return;s&&(this.initial=this.draft=Hi(s)),this.entity=s,s&&Re(this,me,{title:s.technicalName})}catch(s){i()&&(this.error=Z(s))}}changes(){let e={};for(let n of qi){let i=this.draft[n].trim();i!==this.initial[n].trim()&&(e[n]=i)}return e}back(){V(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:n,entityId:i}=this,s=this.changes();if(!(!n||this.saving||Object.keys(s).length===0)){this.saving=!0,this.error="";try{await n.annotate(i,s),i===this.entityId&&(this.saved=!0,this.back())}catch(o){i===this.entityId&&(this.error=`Save failed: ${Z(o)}`)}finally{i===this.entityId&&(this.saving=!1)}}}edit(e){return n=>{this.draft={...this.draft,[e]:n.target.value}}}line(e,n){return a`<div>
      <label for=${e}>${n}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${ir(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,n=["",...St,...e&&!St.includes(e)?[e]:[]];return a`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit("confidentiality")}>
        ${n.map(i=>a`<option value=${i}>${i||"(unset)"}</option>`)}
      </select>
    </div>`}renderForm(){let e=Object.keys(this.changes()).length>0;return a`<form @submit=${this.save}>
      <fieldset class="panel" ?disabled=${this.saving}>
        <div>
          <label for="definition">Definition</label>
          <textarea
            id="definition"
            name="definition"
            rows="4"
            .value=${ir(this.draft.definition)}
            @input=${this.edit("definition")}
          ></textarea>
        </div>
        ${this.line("owner","Owner")} ${this.line("lob","Line of business")} ${this.renderSelect()}
      </fieldset>
      <div class="actions">
        ${e?a`<erpl-pill kind="warning">Unsaved changes</erpl-pill>`:c}
        <span class="spacer"></span>
        <button type="button" ?disabled=${this.saving} @click=${this.back}>Cancel</button>
        <button type="submit" class="primary" ?disabled=${!e||this.saving}>Save</button>
      </div>
    </form>`}render(){let{entity:e}=this,n=e?[e.domain,e.objectType,e.technicalName].join(" · "):"";return a`
      ${e?a`<erpl-page-header entity title=${e.displayName||e.technicalName} subtitle=${n}>
            </erpl-page-header>
            ${this.renderForm()}`:c}
      ${e===null?a`<p class="muted">Entity not found</p>`:c}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${this.transport&&this.entityId&&e===void 0&&!this.error?a`<p class="meta">Loading…</p>`:c}
    `}};K.styles=[T,_`
      :host { max-width: 720px; }
      form { margin-top: var(--space-lg); }
      .panel {
        margin: 0;
        min-width: 0;
        display: flex;
        flex-direction: column;
        gap: var(--space-md);
        padding: var(--space-md);
        border: 1px solid var(--line);
        border-radius: var(--radius-lg);
      }
      label { display: block; margin-bottom: var(--space-xxs); font-weight: 600; }
      input, textarea, select {
        display: block;
        width: 100%;
        padding: 7px 10px;
        border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm);
        background: var(--canvas-bg);
        color: var(--ink);
        font: inherit;
      }
      textarea { resize: vertical; }
      .actions { display: flex; align-items: center; gap: var(--space-xs); margin-top: var(--space-md); }
      .spacer { flex: 1; }
      button {
        padding: 7px 14px;
        border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm);
        background: var(--canvas-bg);
        color: var(--ink);
        font: inherit;
        font-weight: 600;
        cursor: pointer;
      }
      button.primary { border-color: var(--primary); background: var(--primary); color: var(--on-primary); }
      button:hover:not(:disabled) { background: var(--inset-bg); }
      button.primary:hover:not(:disabled) { background: var(--primary-hover); }
      button:disabled { opacity: 0.5; cursor: default; }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([y({attribute:"entity-id"})],K.prototype,"entityId",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],K.prototype,"transport",2),p([v()],K.prototype,"entity",2),p([v()],K.prototype,"initial",2),p([v()],K.prototype,"draft",2),p([v()],K.prototype,"saving",2),p([v()],K.prototype,"error",2),K=p([C("erpl-curate")],K);var At=Ie(class extends pe{constructor(){super(...arguments),this.key=c}render(t,r){return this.key=t,r}update(t,[r,e]){return r!==this.key&&(ze(t),this.key=r),e}});var Jr=(t,r,e)=>{let n=new Map;for(let i=r;i<=e;i++)n.set(t[i],i);return n},Kr=Ie(class extends pe{constructor(t){if(super(t),t.type!==ae.CHILD)throw Error("repeat() can only be used in text expressions")}dt(t,r,e){let n;e===void 0?e=r:r!==void 0&&(n=r);let i=[],s=[],o=0;for(let l of t)i[o]=n?n(l,o):o,s[o]=e(l,o),o++;return{values:s,keys:i}}render(t,r,e){return this.dt(t,r,e).values}update(t,[r,e,n]){let i=Vr(t),{values:s,keys:o}=this.dt(r,e,n);if(!Array.isArray(i))return this.ut=o,s;let l=this.ut??=[],d=[],m,b,g=0,h=i.length-1,w=0,x=s.length-1;for(;g<=h&&w<=x;)if(i[g]===null)g++;else if(i[h]===null)h--;else if(l[g]===o[w])d[w]=ue(i[g],s[w]),g++,w++;else if(l[h]===o[x])d[x]=ue(i[h],s[x]),h--,x--;else if(l[g]===o[x])d[x]=ue(i[g],s[x]),Be(t,d[x+1],i[g]),g++,x--;else if(l[h]===o[w])d[w]=ue(i[h],s[w]),Be(t,i[g],i[h]),h--,w++;else if(m===void 0&&(m=Jr(o,w,x),b=Jr(l,g,h)),m.has(l[g]))if(m.has(l[h])){let P=b.get(o[w]),G=P!==void 0?i[P]:null;if(G===null){let le=Be(t,i[g]);ue(le,s[w]),d[w]=le}else d[w]=ue(G,s[w]),Be(t,i[g],G),i[P]=null;w++}else Ct(i[h]),h--;else Ct(i[g]),g++;for(;w<=x;){let P=Be(t,d[x+1]);ue(P,s[w]),d[w++]=P}for(;g<=h;){let P=i[g++];P!==null&&Ct(P)}return this.ut=o,ze(t,d),q}});var X=class extends k{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let n=new Set(this.open);n.delete(e)||n.add(e),this.open=n}cells(e,n=""){return e.map((i,s)=>a`<div class="cell ${n}" style="flex-grow:${this.columns?.[s]??1}">${i}</div>`)}renderRow(e,n,i){let s=e.detail!==void 0&&e.detail!==null,o=s&&this.open.has(n),l=s?()=>this.toggle(n):e.onClick,d=m=>{m.target!==m.currentTarget||m.key!=="Enter"&&m.key!==" "||(m.preventDefault(),l?.())};return a`<div class="item">
      <div
        class="line row"
        role=${l?"button":c}
        tabindex=${l?"0":c}
        aria-expanded=${s?String(o):c}
        @click=${l??c}
        @keydown=${l?d:c}
      >
        ${i?a`<span class="chevron" aria-hidden="true">${s?o?"▾":"▸":""}</span>`:c}
        ${this.cells(e.cells)}
      </div>
      ${o?a`<div class="detail">${e.detail}</div>`:c}
    </div>`}render(){let e=this.rows.some(n=>n.detail!==void 0&&n.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${e?a`<span class="chevron"></span>`:c}
            ${this.cells(this.header.map(n=>n.toUpperCase()),"caps")}
          </div>`:c}
      ${Kr(this.rows,(n,i)=>n.id??`#${i}`,(n,i)=>this.renderRow(n,n.id??`#${i}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:c}
    `}};X.styles=[T,Q,_`
      :host { display: block; overflow-x: auto; }
      .line { display: flex; align-items: center; gap: var(--space-sm); min-height: 30px; padding: 5px 0; }
      /* The same least width in every row keeps the columns aligned; a narrow table scrolls. */
      .cell { flex-basis: 0; min-width: 11ch; overflow-wrap: break-word; hyphens: auto; }
      /* Names and ids have no places to break of their own. */
      .mono { overflow-wrap: anywhere; hyphens: manual; }
      .chevron { width: 12px; flex: none; color: var(--ink-subtle); }
      .head { border-bottom: 1px solid var(--line); }
      .item + .item { border-top: 1px solid var(--line); }
      .row[tabindex] { cursor: pointer; }
      .row[tabindex]:hover { background: var(--inset-bg); }
      .detail { background: var(--inset-bg); padding: var(--space-xs) var(--space-sm) var(--space-xs) 24px; }
      .empty { padding: var(--space-xs) 0; color: var(--ink-subtle); }
    `],p([y({attribute:!1})],X.prototype,"header",2),p([y({attribute:!1})],X.prototype,"rows",2),p([y({attribute:!1})],X.prototype,"columns",2),p([y({attribute:"empty-text"})],X.prototype,"emptyText",2),p([v()],X.prototype,"open",2),X=p([C("erpl-divided-table")],X);var Ue=class extends k{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(e=>a`<dt class="muted">${e.label}</dt><dd class="${e.mono?"mono":""} ${e.multiline?"multiline":""}">${e.value??""}</dd>`)}
    </dl>`}};Ue.styles=[T,_`
      dl { display: grid; grid-template-columns: var(--kv-key-width, minmax(0, min(160px, 40%))) minmax(0, 1fr);
        margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: break-word; hyphens: auto; }
      dd.mono, dd .mono { overflow-wrap: anywhere; hyphens: manual; }
      .multiline { white-space: pre-wrap; }
    `],p([y({attribute:!1})],Ue.prototype,"entries",2),Ue=p([C("erpl-kv-table")],Ue);var Ae=t=>t.filter(r=>r.value!==null&&r.value!==void 0&&r.value!=="");function Et(t,r){return t===null?null:t?r?`Yes (${r})`:"Yes":"No"}function sr(t){return t.constant!==null?`constant '${t.constant}'`:t.source??(t.isNull?"null":"")}function Wr(t){let r=Array.from({length:Math.max(t.leftFields.length,t.rightFields.length)},(n,i)=>`${t.leftFields[i]??"?"} = ${t.rightFields[i]??"?"}`).join(", "),e=Object.entries(t.properties).map(([n,i])=>`${n} ${i}`);return[r,...e].filter(Boolean).join(" · ")}function qe(t,r){return t?r?a`${t} (${r})`:t:null}function Gr(t,r){return[t.formula,t.constant!==null?`constant '${t.constant}'`:null,t.lookupObject!==null?a`${["lookup",t.lookupType].filter(Boolean).join(" ")} ${r(t.lookupObject)}`:null,[t.routineClass,t.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((n,i)=>a`${i?" · ":""}${n}`)}function Qr(t){return[t.kind,[t.className,t.method].filter(Boolean).join("=>"),t.field].filter(Boolean).join(" · ")}function Yr(t,{block:r,name:e}){let n=Ae([{label:"Type",value:t.type},{label:"Source",value:qe(e(t.sourceName),t.sourceType),mono:!0},{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Target",value:qe(e(t.targetName),t.targetType),mono:!0},{label:"Update mode",value:t.updateMode},{label:"Semantic group",value:t.semanticGroup.join(", "),mono:!0},{label:"Filter routine",value:t.filterRoutine,mono:!0},...t.settings.map(([s,o])=>({label:s,value:o,mono:!0})),{label:"Program flow",value:t.flow.join(" → ")}]),i=t.filters.map((s,o)=>({id:`filter-${o}`,cells:[a`<span class="mono">${s.field}</span>`,a`<span class="mono">${s.condition}</span>`,s.selected?"Yes":""],detail:s.routine?a`<pre class="mono" style="margin:0;overflow-x:auto">${s.routine}</pre>`:void 0}));return[r("dtp","Data transfer process",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`),i.length?r("dtp-filters","Filters",a`<erpl-divided-table
          .header=${["Field","Selection","Selected"]}
          .columns=${[2,4,1]}
          .rows=${i}
        ></erpl-divided-table>`):c]}function Zr(t,{block:r}){let e=Ae([{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Type",value:t.type},{label:"Delta process",value:t.deltaProcess,mono:!0},{label:"Application component",value:t.applicationComponent,mono:!0},{label:"Adapter",value:t.adapter,mono:!0},...t.delta.map(([s,o])=>({label:s,value:o,mono:!0}))]),n=t.segments.map(s=>({id:s.id,cells:[a`<span class="mono">${s.id}</span>`,s.description,[s.psaVersion&&`PSA version ${s.psaVersion}`,(s.dateFrom||s.dateTo)&&`valid ${s.dateFrom??""} – ${s.dateTo??""}`,s.language&&`language ${s.language}`].filter(Boolean).join(" · ")]})),i=t.fields.map(s=>({id:s.name,cells:[a`<span class="mono">${s.name}</span>`,s.dataType,a`<span class="mono">${s.conversion}</span>`,s.transfer===null?"":s.transfer?"Yes":"No"]}));return[r("rsds","DataSource",a`<erpl-kv-table .entries=${e}></erpl-kv-table>`),n.length?r("segments","Segments",a`<erpl-divided-table
          .header=${["Segment","Description","Technical"]}
          .columns=${[1,2,4]}
          .rows=${n}
        ></erpl-divided-table>`):c,i.length?r("rsds-fields","Transfer and conversion",a`<erpl-divided-table
          .header=${["Field","Type","Conversion","Transfer"]}
          .columns=${[3,1,1,1]}
          .rows=${i}
        ></erpl-divided-table>`):c]}var Vi={rows:"Rows",columns:"Columns",free:"Free"},Ji={CharacteristicValue:"characteristic value",HierarchyNodes:"hierarchy nodes",Hierarchy:"hierarchy",Formula:"formula",Text:"text",SingleValue:"single value",SeveralSingleValues:"several single values",Interval:"interval",SelectionOption:"selection option",Optional:"optional",Mandatory:"mandatory",MandatoryWithInitial:"mandatory, initial allowed",UserEntry:"manual entry",SAPExit:"SAP exit",CustomerExit:"customer exit",ReplacementPath:"replacement path",Authorization:"authorization"},Xr=(...t)=>t.filter(Boolean).map(r=>Ji[r]??r).join(" · "),Ki={good:"--success-dot",critical:"--warning-dot",bad:"--danger"},Wi=({rank:t,severity:r,range:e})=>a`<div>
  <span aria-hidden="true" style="display:inline-block;width:8px;height:8px;margin-right:6px;border-radius:50%;
    background:var(${Ki[r??""]??"--ink-subtle"})"></span>Level ${t??"?"}${r?` (${r})`:""}: ${e}</div>`,Ee=t=>a`<span class="mono">${t}</span>`,Gi=(t,{name:r})=>({id:t.name,cells:[a`<div class="mono">${t.name}</div>${t.description?a`<div class="meta">${t.description}</div>`:c}`,Ee(r(t.infoObject)),Xr(t.type,t.represents),Xr(t.inputType,t.processing),Ee(t.defaults.join(", "))]});function en(t,r){let{block:e,name:n}=r,i=(s,o,l,d,m)=>m.length?e(s,o,a`<erpl-divided-table
          .header=${l}
          .columns=${d}
          .rows=${m}
        ></erpl-divided-table>`):c;return[e("query","Query",a`<erpl-kv-table
      .entries=${t.infoProvider?[{label:"Provider",value:n(t.infoProvider),mono:!0}]:[]}
    ></erpl-kv-table>`),i("axes","Rows, columns, free characteristics",["Axis","Characteristic","Description"],[1,3,4],t.characteristics.map(s=>({id:`${s.axis}/${s.name}`,cells:[Vi[s.axis],Ee(s.structure?s.name:n(s.name)),s.title]}))),i("filters","Filters and default values",["Characteristic","Selection","Kind"],[2,5,1],t.filters.map((s,o)=>({id:`${o}/${s.name}`,cells:[Ee(n(s.name)),Ee(s.condition),s.kind]}))),i("variables","Variables",["Variable","InfoObject","Type","Entry","Default"],[6,5,5,5,3],t.variables.map(s=>Gi(s,r))),i("keyfigures","Key figures",["Key figure","Kind","Definition"],[6,3,10],t.keyFigures.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.name,s.kind,Ee(s.exception&&!s.definition?.includes("[exception")?`${s.definition??""} [exception: ${s.exception}]`:s.definition)]}))),i("conditions","Conditions",["Condition","Rule"],[3,5],t.conditions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.active?s.name:`${s.name} (inactive)`,Ee(s.rules.join("; "))]}))),i("exceptions","Exceptions",["Exception","Key figure","Alert levels"],[3,3,5],t.exceptions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.active?s.name:`${s.name} (inactive)`,s.keyFigures.join(", "),s.levels.map(Wi)]})))]}var Qi=new Set(["hcpr_input","lineage","field_mapping","xref","elem-provider"]);function tn(t){return Qi.has(t.kind)||t.kind==="uses"&&t.fromObjectType!=="FUGR/FF"}function Ot(t,r,e){let n=t==="depends-on";return[...r.filter(i=>tn(i)!==n).map(i=>({edge:i,side:"to"})),...e.filter(i=>tn(i)===n).map(i=>({edge:i,side:"from"}))]}async function He(t){let r=await t(),e=[...r.edges];for(;r.nextCursor!==null;)r=await t(r.nextCursor),e.push(...r.edges);return e}var Pt=()=>({refs:new Map,inputs:new Map}),rn=500,Yi=new Set(["lineage","xref","elem-provider"]);async function nn(t,r){let e=Pt(),{id:n,bw:i}=r,s=i&&(i.query||i.trfn||i.dtp);if(!i||!(i.infoObject||i.hcpr||s||i.providerFields.length))return e;let o=async()=>{let d=await He(m=>t.edgesFrom(n,{maxResults:rn,cursor:m}));for(let m of d)m.resolution==="resolved"&&m.toTechnicalName&&e.refs.set(m.toTechnicalName,m.toId)},l=async()=>{let d=await He(m=>t.edgesTo(n,{maxResults:rn,cursor:m}));for(let m of d)m.fromTechnicalName&&(m.kind==="hcpr_input"?e.inputs.set(m.fromTechnicalName,m.fromId):s&&Yi.has(m.kind)&&e.refs.set(m.fromTechnicalName,m.fromId))};return await Promise.allSettled([o(),i.hcpr||s?l():Promise.resolve()]),e}var Zi=200,Xi=200;function es(t){let[r="",e]=t.split("@"),n=r.split(".").join(" › ");return e?`Attribute ${e} of ${n}`:`Element ${n}`}var ts={NAV:"navigation",DIS:"display"},ee=class extends k{constructor(){super(...arguments);this.references=Pt();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:n}=this;if(this.references=Pt(),!e||!n)return;let i=await nn(n,e);e===this.entity&&n===this.transport&&(this.references=i)}name(e,n=this.references.refs){if(!e)return e;let i=n.get(e);if(!i)return e;let s={name:"entity",id:i};return a`<a href=${N(s)} @click=${o=>L(this,o,s)}>${e}</a>`}block(e,n,i){return a`<section data-block=${e}>
      <erpl-section-label .text=${n}></erpl-section-label>
      ${i}
    </section>`}unread(e){if(e.schemaComplete)return c;let n=Math.max(e.unknownPartsTotal,e.unknownParts.length),i=n?`${n} ${n===1?"part":"parts"} not read`:"Some parts not read",s=n-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${i} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul>${e.unknownParts.map(o=>a`<li>${es(o)} <span class="mono meta">${o}</span></li>`)}</ul>
            ${s>0?a`<p class="meta">… and ${s} more</p>`:c}`:c}
    </div>`}missing(e){let n=this.entity?.objectType,i=n==="TRFN"||n==="DTPA";return e.detailsUnavailable===null&&!(i&&!e.trfn&&!e.dtp)?c:this.block("unavailable","Definition",a`<p class="muted" role="note">
      ${e.detailsUnavailable===null?"No definition of this object was read, so its fields and rules are not shown.":`Details not available from this system: ${e.detailsUnavailable}`}
    </p>`)}infoObject(e){let n=e.stockCoverage,i=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),s=(m,b)=>({label:m,value:b&&this.name(b),mono:!0}),o=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:s("Reference characteristic",e.exceptionRefIobj),l=Ae([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},o,s("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},s("Inflow",e.inflowIobj),s("Outflow",e.outflowIobj),s("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:n?.periods},{label:"Stock coverage calculation",value:n?.calculationType},s("Stock key figure",n?.stockKeyfigure??null),s("Demand key figure",n?.demandKeyfigure??null),{label:"Time granularity",value:n?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((m,b)=>a`${b?", ":""}${this.name(m)}`):null,mono:!0},{label:"Master data",value:Et(e.hasMasterData)},{label:"Texts",value:Et(e.hasTexts,i)},{label:"Hierarchies",value:Et(e.hasHierarchies,e.hierarchyTimeDependency)}]),d=e.attributes.map(m=>({id:m.name,cells:[a`<span class="mono">${this.name(m.name)}</span>`,[m.type&&(ts[m.type]??m.type),m.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${m.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${l}></erpl-kv-table>`)}
      ${d.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${d}
          ></erpl-divided-table>`):c}
    `}nodes(e){let n=[...e.nodes];for(let{node:i}of e.inputs)n.some(s=>s.name===i)||n.push({name:i,type:null,isDefault:!1,joins:[]});return n.map(i=>{let s=e.inputs.filter(o=>o.node===i.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(e.mappings.filter(l=>l.node===i.name&&l.input===o.input).length)]}));return this.block(`node-${i.name}`,`${i.type??"node"} ${i.name}`,a`
        ${i.joins.map(o=>a`<p class="join mono">Join: ${Wr(o)}</p>`)}
        ${s.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${s}
            ></erpl-divided-table>`:c}
      `)})}mappings(e){if(!e.mappings.length)return c;let n=this.filter.trim().toLowerCase(),i=n?e.mappings.filter(d=>[d.target,sr(d),d.input,d.node].some(m=>m.toLowerCase().includes(n))):e.mappings,s=new Set(e.mappings.map(d=>d.node)).size>1,o=i.slice(0,Zi).map(d=>({id:`${d.node}/${d.input}/${d.target}`,cells:[a`<span class="mono">${this.name(d.target)}</span>`,a`<span class="mono">← ${sr(d)}</span>`,a`<span class="mono muted">${d.input}</span>`,...s?[a`<span class="mono muted">${d.node}</span>`]:[]]})),l=i.length-o.length;return this.block("mappings","Mappings",a`
      <input
        type="search"
        aria-label="Filter mappings"
        placeholder="Filter ${e.mappings.length} mappings by field or input"
        .value=${this.filter}
        @input=${d=>this.filter=d.target.value}
      />
      <erpl-divided-table
        .header=${["Target","Source","Input",...s?["Node"]:[]]}
        .rows=${o}
        empty-text="No mapping matches"
      ></erpl-divided-table>
      ${l>0?a`<p class="meta">${l} more — narrow the filter.</p>`:c}
    `)}transformation(e){let n=Ae([{label:"Source",value:qe(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:qe(this.name(e.targetName),e.targetType),mono:!0}]),i=e.rules.map((o,l)=>({id:`rule-${l}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${Gr(o,d=>this.name(d))}</span>`]})),s=e.routines.map((o,l)=>({id:`routine-${l}`,cells:[a`<span class="mono">${Qr(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`)}
      ${i.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${i}
          ></erpl-divided-table>`):c}
      ${s.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${s}></erpl-divided-table>`):c}
    `}providerFields(e){if(!e.providerFields.length||this.viewed(e))return c;let n=e.providerFields.slice(0,Xi).map((s,o)=>({id:`field-${o}`,cells:[a`<span class="mono">${s.name}</span>`,a`<span class="mono">${this.name(s.infoObject)}</span>`,a`<span class="mono">${s.dimension}</span>`,[s.role?.replaceAll("_"," "),s.aggregation].filter(Boolean).join(" · ")]})),i=e.providerFields.length-n.length;return this.block("fields","Provider fields",a`
      <erpl-divided-table .header=${["Field","InfoObject","Dimension","Role"]} .columns=${[2,2,2,2]}
        .rows=${n}></erpl-divided-table>
      ${i>0?a`<p class="meta">${i} more — <span class="mono">erpl-adt catalog get</span> shows all.</p>`:c}
    `)}viewed(e){return!!(e.infoObject||e.adso||e.hcpr||e.trfn||e.query||e.dtp||e.rsds)}other(e){if(this.viewed(e))return c;let n=Object.keys(e.raw).filter(i=>i!=="schema_complete"&&i!=="details_unavailable"&&!i.startsWith("unknown_parts")&&!(i==="provider_fields"&&e.providerFields.length));return n.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${n.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):c}render(){let e=this.entity?.bw;if(!e)return c;let n=e.adso?Ae([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[],i={block:(s,o,l)=>this.block(s,o,l),name:s=>this.name(s)};return a`
      ${this.missing(e)}
      ${this.unread(e)}
      ${e.query?en(e.query,i):c}
      ${e.dtp?Yr(e.dtp,i):c}
      ${e.rsds?Zr(e.rsds,i):c}
      ${e.infoObject?this.infoObject(e.infoObject):c}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`):c}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:c}
      ${e.trfn?this.transformation(e.trfn):c}
      ${this.providerFields(e)}
      ${this.other(e)}
    `}};ee.styles=[T,_`
      section { margin-top: var(--space-section-gap); }
      section:first-of-type { margin-top: 0; }
      erpl-section-label { margin-bottom: var(--space-xs); }
      p.join { margin-bottom: var(--space-xxs); overflow-wrap: anywhere; }
      .unread { margin-bottom: var(--space-md); }
      button {
        padding: 0;
        border: 0;
        background: none;
        font: inherit;
        color: var(--ink-muted);
        cursor: pointer;
      }
      button:hover { text-decoration: underline; }
      ul { margin: var(--space-xxs) 0 0; padding-left: var(--space-md); color: var(--ink-muted); }
      input {
        width: 100%;
        max-width: 320px;
        margin-bottom: var(--space-xs);
        padding: 4px 8px;
        border: 1px solid var(--line-strong);
        background: var(--canvas-bg);
        color: var(--ink);
        font: inherit;
      }
    `],p([y({attribute:!1})],ee.prototype,"entity",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],ee.prototype,"transport",2),p([v()],ee.prototype,"references",2),p([v()],ee.prototype,"filter",2),p([v()],ee.prototype,"showUnread",2),ee=p([C("erpl-bw-section")],ee);var j=t=>typeof t=="object"&&t!==null&&!Array.isArray(t),S=t=>j(t)?t:null,$=t=>Array.isArray(t)?t.filter(j):[],f=t=>typeof t=="string"?t:null;function u(t){return typeof t=="string"?t===""?null:t:typeof t=="number"||typeof t=="boolean"?String(t):null}var I=t=>Array.isArray(t)?t.map(u).filter(r=>r!==null):[],R=t=>typeof t=="number"?Math.trunc(t):null,A=t=>typeof t=="boolean"?t:null,rs=new Set(["aq","id","sap","psa","dtp","ods","odp","sid","abap","hana","bw","ncum","url"]);function lt(t){let e=t.replace(/([a-z0-9])([A-Z])/g,"$1 $2").split(/[\s_]+/).filter(Boolean).map(n=>rs.has(n.toLowerCase())?n.toUpperCase():n.toLowerCase()).join(" ");return e.charAt(0).toUpperCase()+e.slice(1)}var Mt=t=>t==="true"?"Yes":t==="false"?"No":t;function or(t){let r=t.objectType.split("/")[0];return r==="ADSO"?"adso":r==="IOBJ"?["KYF","UNI"].includes(t.objectSubtype??"")?null:"infoobject":r==="RSDS"?"datasource":r==="TABL"||r==="DDLS"||r==="VIEW"?"table":null}function sn(t){let r=$(t.columns).map(e=>({name:f(e.name)??"",description:f(e.description),key:A(e.key)??!1}));return{table:f(t.table)??"",what:f(t.what)??"",system:f(t.system),columns:r,rows:(Array.isArray(t.rows)?t.rows:[]).filter(Array.isArray).map(e=>e.map(n=>j(n)?JSON.stringify(n):String(n??""))),totalRows:R(t.total_rows),limitReached:A(t.limit_reached)??!1,notes:I(t.notes)}}var on="adt_data_preview",ns=[10,100,500,1e3],is={adso:[["","Active data"],["inbound","Inbound data"],["changelog","Change log"]],infoobject:[["","Attributes"],["time-dependent","Time-dependent"],["texts","Texts"]]},H=class extends k{constructor(){super(...arguments);this.loading=!1;this.failure="";this.rowCount=100;this.selected="";this.request=0}willUpdate(e){!(e.has("entity")&&e.get("entity")?.id!==this.entity?.id)&&!e.has("transport")||(this.request+=1,this.data=void 0,this.failure="",this.loading=!1,this.selected="",this.check())}async check(){this.available=void 0;let e=this.transport,n=[];try{n=await e?.toolArguments?.(on)??[]}catch{}e===this.transport&&(this.available=n.length>0)}async load(){let e=this.entity,n=e&&or(e);if(!e||!n||!this.transport)return;let i=++this.request;this.loading=!0,this.failure="";try{let s=await this.transport.callTool(on,{object:e.technicalName,object_type:n,part:(n==="datasource"?e.bw?.rsds?.sourceSystem:this.selected)||void 0,rows:this.rowCount,format:"json"});if(i!==this.request)return;this.data=sn(s)}catch(s){if(i!==this.request)return;this.data=void 0,this.failure=Z(s)}this.loading=!1}choose(e,n){n(e.target.value),(this.data||this.failure||this.loading)&&this.load()}renderBar(e){let n=is[e];return a`<div class="bar">
      ${n?a`<select aria-label="Which data" @change=${i=>this.choose(i,s=>this.selected=s)}>
            ${n.map(([i,s])=>a`<option value=${i} ?selected=${i===this.selected}>${s}</option>`)}
          </select>`:c}
      <select aria-label="Rows" @change=${i=>this.choose(i,s=>this.rowCount=Number(s))}>
        ${ns.map(i=>a`<option value=${i} ?selected=${i===this.rowCount}>${i} rows</option>`)}
      </select>
      <button ?disabled=${this.loading} @click=${()=>void this.load()}>
        ${this.data||this.failure?"Refresh":"Load preview"}
      </button>
      ${this.loading?a`<span class="muted" role="status">Reading from SAP…</span>`:c}
    </div>`}renderData(e){let n=`${e.rows.length} ${e.rows.length===1?"row":"rows"}`;return a`<p class="meta">
        ${n} from <span class="mono">${e.table}</span> (${e.what})${e.limitReached?", the limit: there may be more":""}${e.system?` · live from ${e.system}`:""}
      </p>
      ${e.notes.map(i=>a`<p class="meta">${i}</p>`)}
      ${e.rows.length===0?a`<p class="muted">The table has no rows.</p>`:a`<div class="scroll" tabindex="0" aria-label="Preview rows">
            <table class="mono">
              <thead>
                <tr>${e.columns.map(i=>a`<th title=${i.description??""}>${i.name}</th>`)}</tr>
              </thead>
              <tbody>
                ${e.rows.map(i=>a`<tr>${i.map(s=>a`<td title=${s}>${s}</td>`)}</tr>`)}
              </tbody>
            </table>
          </div>`}`}render(){let e=this.entity&&or(this.entity);return e?a`<section>
      <erpl-section-label text="Data preview"></erpl-section-label>
      ${this.available===void 0?c:this.available?a`${this.renderBar(e)}
              ${this.failure?a`<p role="alert">Could not read the data: ${this.failure}</p>`:c}
              ${this.data?this.renderData(this.data):c}`:a`<p class="muted">Data preview needs a live SAP connection. Start the server with
              <span class="mono">erpl-adt catalog webui &lt;catalog&gt; --live</span> and your connection
              flags or profile.</p>`}
    </section>`:c}};H.styles=[T,Q,_`
      erpl-section-label { display: block; padding-bottom: var(--space-xs); border-bottom: 1px solid var(--line);
        margin-bottom: var(--space-xs); }
      .bar { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xs); margin-bottom: var(--space-xs); }
      button, select { height: 28px; padding: 0 var(--space-sm); border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); color: var(--ink); font: inherit; cursor: pointer; }
      button:hover:enabled { background: var(--inset-bg); }
      button:disabled { cursor: default; color: var(--ink-subtle); }
      .scroll { max-height: 420px; overflow: auto; border: 1px solid var(--line); border-radius: var(--radius-sm); }
      table { border-collapse: collapse; width: 100%; white-space: pre; }
      th, td { padding: 4px var(--space-sm); text-align: left; border-bottom: 1px solid var(--line);
        max-width: 40ch; overflow: hidden; text-overflow: ellipsis; }
      th { position: sticky; top: 0; background: var(--inset-bg); font-weight: 600; }
    `],p([y({attribute:!1})],H.prototype,"entity",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],H.prototype,"transport",2),p([v()],H.prototype,"available",2),p([v()],H.prototype,"loading",2),p([v()],H.prototype,"failure",2),p([v()],H.prototype,"data",2),p([v()],H.prototype,"rowCount",2),p([v()],H.prototype,"selected",2),H=p([C("erpl-data-preview")],H);var ss=7;function ln(t,r){let e=Se(t.extractedAt);return[t.domain,t.objectType,t.technicalName,e&&`extracted ${_t(e,r)}`].filter(Boolean).join(" · ")}function dn(t,r){if(t.bw&&(!t.bw.schemaComplete||t.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(t.isCurated)return{kind:"success",label:"Curated"};let e=Se(t.extractedAt),n=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate());return e&&(n(r)-n(e))/864e5>ss?{kind:"neutral",label:"Stale"}:null}var cn=t=>t.filter(r=>!!r.value);function pn(t){return cn([{label:"Definition",value:t.bizDefinition,multiline:!0},{label:"Owner",value:t.bizOwner},{label:"Line of business",value:t.bizLob},{label:"Confidentiality",value:t.bizConfidentiality&&Rt(t.bizConfidentiality)},{label:"Curated by",value:t.bizCuratedBy},{label:"Curated at",value:se(t.bizCuratedAt)}])}function un(t){if(!t.dataType)return"";let r=t.notes?.precision,e=t.length??(typeof r=="number"?r:null);return e===null?t.dataType:`${t.dataType}(${t.decimals?`${e},${t.decimals}`:e})`}function os(t){return j(t)?[[t.low,t.high].filter(e=>e!==void 0&&e!=="").join(" – "),t.text].filter(Boolean).join(" "):String(t)}var as=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function ls(t){return t.annotations?t.annotations.map(String):Object.entries(t.notes??{}).filter(([r,e])=>!as.has(r)&&!(r==="info_object"&&e===t.name)).map(([r,e])=>`${r}: ${typeof e=="object"?JSON.stringify(e):e}`)}var an=t=>t.length?a`${t.map(r=>a`<div>${r}</div>`)}`:null;function mn(t){return cn([{label:"Check table",value:t.checkTable,mono:!0},{label:"Fixed values",value:an((t.fixedValues??[]).map(os))},{label:"Aggregation",value:t.aggregation},{label:"Unit",value:t.unit,mono:!0},{label:"Exception aggregation",value:t.exceptionAggregation},{label:"Non-cumulative",value:t.nonCumulative?"Yes":null},{label:"Formula",value:t.formula,mono:!0},{label:"Source expression",value:t.sourceExpression,mono:!0},{label:"Annotations",value:an(ls(t)),mono:!0}])}var W=class extends k{constructor(){super(...arguments);this.entityId="";this.readOnly=!1;this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let n=this.renderRoot.querySelector(".more");n&&!e.composedPath().includes(n)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let n=await this.transport.getEntity(this.entityId);if(e!==this.request)return;this.entity=n,Re(this,Tt,{id:this.entityId,entity:n}),Re(this,me,{title:n?n.technicalName:"Not found"})}catch(n){e===this.request&&(this.failure=n instanceof Error?n.message:String(n))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,n){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,V(this,n)}}>${e}</button>`}link(e,n,i=""){return a`<a class=${i} href=${N(e)}
      @click=${s=>L(this,s,e)}>${n}</a>`}renderHeader(e,n){let i=dn(e,n);return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}>
        ${i?a`<erpl-pill slot="pill" kind=${i.kind}>${i.label}</erpl-pill>`:c}
        ${this.readOnly?c:a`<div slot="actions" class="actions">
          ${this.link({name:"curate",id:e.id},"Curate","primary")}
          <div class="more" @keydown=${this.closeMenu}>
            <button aria-label="More actions" aria-haspopup="menu" aria-expanded=${String(this.menuOpen)}
              @click=${()=>this.menuOpen=!this.menuOpen}>…</button>
            ${this.menuOpen?a`<div role="menu">
                  ${this.menuItem("Export",{name:"feed",entity:e.id})}
                  ${this.menuItem("Relationships",{name:"relate",id:e.id})}
                </div>`:c}
          </div>
        </div>`}
      </erpl-page-header>
      <div class="subtitle mono">${ln(e,n)}</div>
    </header>`}renderContext(e){let n=pn(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${n.length?a`<erpl-kv-table .entries=${n}></erpl-kv-table>`:a`<p class="muted">Not curated yet${this.readOnly?c:a` · ${this.link({name:"curate",id:e.id},"Add business context")}`}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return c;let n=e.fields.some(d=>d.role),i=e.fields.some(d=>d.dataType),s=e.fields.some(d=>d.description),o=(...d)=>d.filter(([m])=>m).map(([,m])=>m),l=e.fields.map(d=>{let m=mn(d);return{id:d.name,cells:o([!0,a`<span class="mono">${d.name}</span>${d.isKey?a` <span class="meta">key</span>`:c}`],[n,d.role?.replace(/_/g," ")??""],[i,a`<span class="mono">${un(d)}</span>`],[s,d.description??""]),detail:m.length?a`<erpl-kv-table .entries=${m}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${At(e.id,a`<erpl-divided-table
          .header=${o([!0,"Name"],[n,"Role"],[i,"Type"],[s,"Description"])}
          .columns=${o([!0,3],[n,2],[i,2],[s,4])} .rows=${l}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.entity;if(e===void 0)return a`<p class="note">Loading…</p>`;if(e===null)return a`<div class="note">
        <p>This entity is not in the catalog.</p>
        <p>It may not have been synced, or the link is from another catalog.</p>
        <slot name="missing"></slot>
      </div>`;let n=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(e,n)} ${this.renderContext(e)}
      ${e.bw?a`<erpl-bw-section .entity=${e} .transport=${this.transport}></erpl-bw-section>`:c}
      ${this.renderFields(e)}
      ${this.readOnly?c:a`<erpl-data-preview .entity=${e} .transport=${this.transport}></erpl-data-preview>`}
    </div>`}};W.styles=[T,_`
      :host { height: 100%; min-width: 0; overflow-y: auto; }
      .page { display: flex; flex-direction: column; gap: var(--space-section-gap);
        max-width: 960px; padding: var(--space-page-padding); }
      .note { padding: var(--space-page-padding); color: var(--ink-muted); }
      .subtitle { margin-top: var(--space-xxs); color: var(--ink-muted); overflow-wrap: anywhere; }
      section > erpl-section-label { padding-bottom: var(--space-xs); border-bottom: 1px solid var(--line);
        margin-bottom: var(--space-xs); }
      .actions { display: flex; gap: var(--space-xs); }
      button, a.primary { display: inline-flex; align-items: center; height: 28px; padding: 0 var(--space-sm);
        border: 1px solid var(--line-strong); border-radius: var(--radius-sm); background: var(--canvas-bg);
        color: var(--ink); font: inherit; cursor: pointer; }
      button:hover { background: var(--inset-bg); }
      a.primary { border-color: var(--primary); background: var(--primary); color: var(--on-primary); }
      a.primary:hover { background: var(--primary-hover); text-decoration: none; }
      .more { position: relative; }
      [role='menu'] { position: absolute; top: calc(100% + var(--space-xxs)); right: 0; z-index: 1;
        min-width: 160px; padding: var(--space-xxs); border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); box-shadow: var(--shadow-xs); }
      [role='menuitem'] { display: flex; width: 100%; border: 0; }
    `],p([y({attribute:"entity-id"})],W.prototype,"entityId",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],W.prototype,"transport",2),p([y({attribute:"read-only",type:Boolean})],W.prototype,"readOnly",2),p([y({attribute:!1})],W.prototype,"now",2),p([v()],W.prototype,"entity",2),p([v()],W.prototype,"failure",2),p([v()],W.prototype,"menuOpen",2),W=p([C("erpl-entity-page")],W);var ge=class{constructor(r,e){this.host=r;this.panels=e;this.stop=[];r.addController(this)}hostConnected(){let r=()=>this.host.requestUpdate();if(window.addEventListener("resize",r),this.stop=[...this.panels.map(e=>e.subscribe(r)),()=>window.removeEventListener("resize",r)],typeof ResizeObserver<"u"){let e=new ResizeObserver(r);e.observe(this.host),this.stop.push(()=>e.disconnect())}}hostDisconnected(){for(let r of this.stop)r();this.stop=[]}};var gn="http://www.w3.org/2000/svg",hn="http://www.w3.org/1999/xlink",ds=new Set(["svg","g","defs","desc","title","rect","circle","ellipse","line","polyline","polygon","path","text","tspan","marker","linearGradient","radialGradient","stop","clipPath","pattern","mask"]),fn=t=>new Set(t.split(" ")),cs=fn("id class role x y x1 y1 x2 y2 dx dy cx cy r rx ry width height viewbox preserveaspectratio d points transform fill fill-opacity fill-rule stroke stroke-width stroke-opacity stroke-dasharray stroke-dashoffset stroke-linecap stroke-linejoin stroke-miterlimit paint-order opacity color visibility display pointer-events font-family font-size font-weight font-style letter-spacing text-anchor dominant-baseline alignment-baseline marker-start marker-mid marker-end markerwidth markerheight markerunits refx refy orient offset stop-color stop-opacity gradientunits gradienttransform patternunits patterncontentunits patterntransform clip-path clip-rule clippathunits mask maskunits maskcontentunits vector-effect style href"),ps=fn("fill fill-opacity stroke stroke-width stroke-opacity stroke-dasharray stroke-linecap stroke-linejoin opacity color font-family font-size font-weight font-style letter-spacing text-anchor dominant-baseline pointer-events stop-color stop-opacity"),us=t=>!t.includes("\\")&&!/image-set|image\s*\(|cross-fade|url\s*\((?!\s*["']?\s*#)/i.test(t),ms=t=>t.split(";").filter(r=>ps.has(r.split(":")[0].trim().toLowerCase())).join(";").trim();function hs(t){let r=t.localName.toLowerCase(),e=t.value;return t.name==="xmlns"||/^(xmlns|xml):/.test(t.name)||!cs.has(r)&&!/^(data|aria)-/.test(r)||!us(e)?null:r==="href"?e.trim().startsWith("#")?e:null:r==="style"?ms(e)||null:e}function bn(t){let r=document.createElementNS(gn,t.localName);for(let e of t.attributes){let n=hs(e);n!==null&&(e.namespaceURI===hn?r.setAttributeNS(hn,e.name,n):e.name.includes(":")||r.setAttribute(e.name,n))}for(let e of t.childNodes)e.nodeType===Node.TEXT_NODE?r.append(e.textContent??""):e.nodeType===Node.ELEMENT_NODE&&vn(e)&&r.append(bn(e));return r}var vn=t=>(t.namespaceURI===gn||t.namespaceURI===null)&&ds.has(t.localName);function yn(t){let r=new DOMParser().parseFromString(t,"image/svg+xml"),e=r.documentElement;return!e||e.localName!=="svg"||!vn(e)||r.getElementsByTagName("parsererror").length?null:bn(e)}var gs="erpl-graph-state",wn="(prefers-color-scheme: dark)",fs=.6,bs=1.25,jt=1.25,vs=240,ys=16;function ws({upstream:t,downstream:r}){return!t&&!r?"Not everything is shown: the lineage goes on beyond this graph.":`Not everything is shown: ${[t&&`${t} upstream`,r&&`${r} downstream`].filter(Boolean).join(" and ")} objects are left out.`}function xs(){let t=document.documentElement.dataset.theme;return t==="light"||t==="dark"?t:window.matchMedia?.(wn).matches?"dark":"light"}var F=class extends k{constructor(){super();this.entityId="";this.direction="both";this.depth=3;this.thumbnail=!1;this.resizable=!1;this.unavailable="";this.zoom=null;this.natural=0;this.naturalHeight=0;this.centred="";this.tall=0;this.height=new oe({name:"height.lineage",min:200,max:()=>window.innerHeight*3});this.request=0;this.onScheme=()=>void this.load();new ge(this,[this.height])}connectedCallback(){super.connectedCallback(),this.scheme=window.matchMedia?.(wn),this.scheme?.addEventListener("change",this.onScheme)}disconnectedCallback(){this.scheme?.removeEventListener("change",this.onScheme),this.resize?.disconnect(),this.resize=void 0,super.disconnectedCallback()}willUpdate(e){["entityId","direction","depth","transport"].some(n=>e.has(n))&&(this.picture=void 0,this.unavailable="",this.zoom=null,this.load())}updated(){let e=this.resizable?this.height.size:void 0;this.toggleAttribute("data-sized",e!==void 0),e!==void 0&&this.style.setProperty("--graph-height",`${e}px`),this.size(),this.resizable&&(this.tall=this.renderRoot.querySelector(".canvas")?.offsetHeight??0);let n=this.unavailable?"none":this.picture?this.picture.diagram.edges.length?"ready":"empty":"loading";this.dataset.state!==n&&(this.dataset.state=n,this.dispatchEvent(new CustomEvent(gs,{detail:n})))}size(){let e=this.renderRoot.querySelector(".canvas"),n=this.picture?.svg;if(!e||!n||this.thumbnail||!this.natural)return;if(!this.resize&&typeof ResizeObserver<"u"){this.resize=new ResizeObserver(()=>this.zoom===null&&this.size()),this.resize.observe(this);let l=this.getRootNode().host;l&&this.resize.observe(l)}this.fitFrame(e);let i=e.clientWidth,s=this.scale(e);n.style.width=`${Math.round(this.natural*s)}px`;let o=this.zoom===null?`${i}x${this.highest(e)}`:this.centred;i&&(this.shown!==this.picture||this.centred!==o)&&(this.shown=this.picture,this.centred=o,this.centre(e))}fitFrame(e){let n=getComputedStyle(this),i=Number.parseFloat(n.getPropertyValue("--erpl-frame-height"));if(!i){e.style.maxHeight="";return}let s=Number.parseFloat(n.getPropertyValue("--erpl-graph-max-height"))||1/0,o=i-e.getBoundingClientRect().top-ys;e.style.maxHeight=`${Math.round(Math.max(vs,Math.min(s,o)))}px`}highest(e){return(this.resizable?this.height.size:void 0)??(Number.parseFloat(getComputedStyle(e).maxHeight)||0)}scale(e){if(this.zoom!==null)return this.zoom;let n=e?.clientWidth??0;if(!n)return 1;let i=this.highest(e),s=this.resizable?window.innerHeight-e.getBoundingClientRect().top:0;s>this.height.min&&(i=Math.min(i||s,s));let o=i&&this.naturalHeight?i/this.naturalHeight:1/0;return Math.min(bs,Math.max(fs,Math.min(n/this.natural,o)))}centre(e){let n=e.querySelector("rect.current");if(!n)return;let i=n.getBoundingClientRect(),s=e.getBoundingClientRect();i.left>=s.left&&i.right<=s.right&&i.top>=s.top&&i.bottom<=s.bottom||(e.scrollLeft+=i.left+i.width/2-(s.left+s.width/2),e.scrollTop+=i.top+i.height/2-(s.top+s.height/2))}zoomBy(e){let n=this.renderRoot.querySelector(".canvas"),i=this.scale(n)*e;this.zoom=Math.min(4,Math.max(.2,Math.round(i*100)/100))}fit(){this.zoom=null,this.centred=""}async load(){let e=++this.request,{transport:n,entityId:i,direction:s,depth:o}=this;if(!(!n||!i))try{let l=await n.lineageDiagram(i,{direction:s,maxDepth:o,variant:xs()});if(e!==this.request)return;let d=l.renderer!=="none"&&l.svg?yn(l.svg):null;if(!d){this.picture=void 0,this.unavailable=l.reason??"the server sent no picture";return}this.unavailable="",this.picture={diagram:l,svg:this.prepare(d,l)}}catch(l){if(e!==this.request)return;this.picture=void 0,this.unavailable=l instanceof Error?l.message:String(l)}}prepare(e,n){this.natural=Number.parseFloat(e.getAttribute("width")??"")||0,this.naturalHeight=Number.parseFloat(e.getAttribute("height")??"")||0,e.removeAttribute("height"),e.setAttribute("width","100%"),e.setAttribute("role","group"),e.setAttribute("aria-label",e.getAttribute("data-summary")??"Lineage diagram");let i=new Map(n.nodes.map(s=>[s.id,s]));for(let s of e.querySelectorAll("rect[data-node]")){let o=i.get(s.getAttribute("data-node"));if(!o||(o.id===this.entityId&&(s.classList.add("current"),s.setAttribute("aria-current","true")),this.thumbnail))continue;s.setAttribute("tabindex","0"),s.setAttribute("role","link");let l=o.displayName===o.technicalName?"":o.displayName;s.setAttribute("aria-label",[o.technicalName,o.subtype||o.objectType,l].filter(Boolean).join(", "))}return e}open(e){let i=e.target.closest("rect[data-node]")?.getAttribute("data-node");this.thumbnail||!i||!this.picture?.diagram.nodes.some(s=>s.id===i)||(e.preventDefault(),V(this,{name:"entity",id:i}))}onKey(e){e.key==="Enter"||e.key===" "?this.open(e):e.key==="+"||e.key==="="?this.zoomBy(jt):e.key==="-"?this.zoomBy(1/jt):e.key==="0"&&this.fit()}render(){if(this.unavailable)return this.thumbnail?c:a`<p class="meta note">No graph: ${this.unavailable}</p><slot name="fallback"></slot>`;let e=this.picture;if(!e)return this.transport&&this.entityId?a`<p class="meta">Loading…</p>`:c;let{diagram:n,svg:i}=e;if(this.thumbnail){let s={name:"relate",id:this.entityId,lens:"lineage",view:"graph"};return a`<a href=${N(s)} aria-label="Open the lineage graph"
        @click=${o=>L(this,o,s)}><div class="canvas">${i}</div>
        ${n.truncated?a`<span class="meta">Cut off: open the full graph</span>`:c}</a>`}return a`<div class="tools" role="group" aria-label="Zoom">
        <button type="button" aria-label="Zoom out" title="Zoom out (-)" @click=${()=>this.zoomBy(1/jt)}>−</button>
        <button type="button" aria-label="Zoom in" title="Zoom in (+)" @click=${()=>this.zoomBy(jt)}>+</button>
        <button type="button" aria-label="Fit to view" title="Fit to view (0)" @click=${()=>this.fit()}>Fit</button>
      </div>
      <div class="canvas" tabindex="0" aria-label="Lineage graph; plus, minus and 0 zoom"
        @click=${this.open} @keydown=${this.onKey}>${i}</div>
      ${this.resizable?a`<erpl-splitter pane="above" label="Resize lineage graph height" .panel=${this.height}
            .now=${this.tall} .limit=${this.height.max}></erpl-splitter>`:c}
      ${n.edges.length?c:a`<p class="meta note">No data flow is recorded for this entity.</p>`}
      ${n.truncated?a`<p class="meta note">${ws(n.omitted)}</p>`:c}`}};F.styles=[T,_`
      .canvas { overflow: auto; max-height: var(--erpl-graph-max-height, 75vh); }
      :host([data-sized]) .canvas { height: var(--graph-height); max-height: none; }
      :host([thumbnail]) .canvas { max-height: none; }
      .tools { display: flex; justify-content: flex-end; gap: var(--space-xxs); margin-bottom: var(--space-xs); }
      .tools button { min-width: 28px; height: 26px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); color: var(--ink); font: inherit; cursor: pointer; }
      .tools button:hover { background: var(--inset-bg); }
      /* The renderer sizes a type pill by its own font metrics; a browser's run a little wider. */
      .dp-node-badge { font-size: 10px; }
      .canvas > svg { display: block; height: auto; margin: 0 auto; }
      rect[data-node] { cursor: pointer; }
      rect[data-node]:hover { stroke: var(--primary); stroke-width: 2px; }
      rect[data-node].current { fill: var(--primary-soft); stroke: var(--primary); stroke-width: 2.5px; }
      rect[data-node]:focus-visible { outline: none; stroke: var(--primary); stroke-width: 4px; }
      :host([thumbnail]) rect[data-node] { pointer-events: none; }
      a { display: block; }
      .note { margin-top: var(--space-xs); }
    `],p([y({attribute:"entity-id"})],F.prototype,"entityId",2),p([y()],F.prototype,"direction",2),p([y({type:Number})],F.prototype,"depth",2),p([y({type:Boolean,reflect:!0})],F.prototype,"thumbnail",2),p([y({type:Boolean,reflect:!0})],F.prototype,"resizable",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],F.prototype,"transport",2),p([v()],F.prototype,"picture",2),p([v()],F.prototype,"unavailable",2),p([v()],F.prototype,"zoom",2),p([v()],F.prototype,"tall",2),F=p([C("erpl-lineage-graph")],F);var fe=(t,r)=>t<r?-1:t>r?1:0;var Oe=new Set(["ELEM","IOBJ"]),lr=[{code:"ADSO",meaning:"DataStore object (advanced): a BW table that stores data."},{code:"HCPR",meaning:"CompositeProvider: a view that unions or joins other providers."},{code:"MPRO",meaning:"MultiProvider: the older form of a CompositeProvider."},{code:"CUBE",meaning:"InfoCube: an older, star-schema data store."},{code:"IOBJ",meaning:"InfoObject: a characteristic or key figure that fields are built from."},{code:"IOBJ CHA",meaning:"Characteristic: what data is broken down by, e.g. customer."},{code:"IOBJ KYF",meaning:"Key figure: what is measured, e.g. revenue."},{code:"ELEM",meaning:"Query element: a query or one of its reusable parts."},{code:"REP",meaning:"Query (report) on a provider."},{code:"RKF",meaning:"Restricted key figure: a key figure limited to some values."},{code:"CKF",meaning:"Calculated key figure: a key figure computed by a formula."},{code:"RSDS",meaning:"DataSource: data as it arrives from a source system."},{code:"TRFN",meaning:"Transformation: the field mapping and rules of a load."},{code:"DTPA",meaning:"Data transfer process: the job that moves data from a source to a target."}];function Ve(t,r){return t==="ELEM"&&r?r:t==="IOBJ"&&r?`IOBJ ${r}`:t}var xn=t=>lr.find(r=>r.code===t)?.meaning??"";function $s(t){let r=t.replace(/^(DTP|TR)_/,"");return r.length>=24&&/^[0-9A-Z]+$/.test(r)&&/\d/.test(r)}function Je(t,r){let e=!!r&&r!==t;return e&&$s(t)?{title:r,detail:t,mono:!1}:{title:t,detail:e?r:"",mono:!0}}var ks=500,ar=new WeakMap;function $n(t,r){let e=ar.get(t);if(!e){ar.set(t,e=new Map);let i=t.onInvalidate?.(()=>(ar.delete(t),i?.()))}let n=e.get(r);return n||(n=(async()=>{let i=new Map,s;do{let o=await t.search("",{objectType:r,maxResults:ks,cursor:s});for(let{entity:l}of o.hits)l.objectSubtype&&i.set(l.id,l.objectSubtype);s=o.hasMore?o.nextCursor??void 0:void 0}while(s!==void 0);return i})().catch(()=>(e.delete(r),new Map)),e.set(r,n)),n}function _s(t,r){return r==="from"?{id:t.fromId,name:t.fromTechnicalName,title:t.fromDisplayName,objectType:t.fromObjectType??"",subtype:t.fromSubtype}:{id:t.toId,name:t.toTechnicalName,title:t.toDisplayName,objectType:t.toObjectType??"",subtype:t.toSubtype}}function Me(t){let r=new Map;for(let{edge:e,side:n}of t){let i=_s(e,n),s=e.resolution==="resolved"?"":e.resolution,o=s!==""||i.name===null,l=r.get(i.id);l?(l.kinds=[...new Set([...l.kinds,...e.kinds])],o||Object.assign(l,{unsure:o,resolution:s})):r.set(i.id,{...i,kinds:[...new Set(e.kinds)],unsure:o,resolution:s,edge:e,side:n})}return[...r.values()]}var Pe=(t,r)=>Ve(t.objectType,t.subtype??r.get(t.id)),Nt=t=>[...new Set(t.kinds.map(zr))].join(", "),dr=t=>t.resolution?`${Nt(t)} · ${t.resolution}`:Nt(t),be=t=>t.name===null?t.id:Je(t.name,t.title).title;function dt(t,r){return[...t].sort((e,n)=>fe(Pe(e,r),Pe(n,r))||fe(be(e),be(n)))}function Dt(t,r,e){let n=[be(t),t.name,t.title,Pe(t,r),dr(t)].join(" ").toLowerCase();return e.toLowerCase().split(/\s+/).every(i=>n.includes(i))}async function Lt(t,r){let e=[...Oe].filter(i=>r.some(s=>s.objectType===i&&!s.subtype&&s.name!==null)),n=await Promise.all(e.map(i=>$n(t,i)));return new Map(n.flatMap(i=>[...i]))}var Ke=class extends k{constructor(){super(...arguments);this.code=""}updated(){this.title=xn(this.code)}render(){return a`${this.code}`}};Ke.styles=[T,_`
      :host { display: inline-block; flex: none; padding: 0 5px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-xs); font-size: 10px; font-weight: 600; line-height: 1.6;
        letter-spacing: 0.02em; color: var(--ink-muted); white-space: nowrap; vertical-align: 1px; }
      :host([code='']) { display: none; }
    `],p([y()],Ke.prototype,"code",2),Ke=p([C("erpl-type-badge")],Ke);function kn(t){return[{label:"System",value:f(t.system_sid)},{label:t.domain==="BW"?"InfoArea":"Package",value:f(t.package_or_infoarea)},{label:"Changed by",value:f(t.changed_by)},{label:"Changed at",value:se(f(t.changed_at))},{label:"Extracted",value:se(f(t.extracted_at))}].filter(r=>!!r.value)}function _n(t,r){return dt(t,r).map(e=>Cn(e,Nt(e),r))}function Cn(t,r,e){let n=t.name===null?"Not in the catalog":Je(t.name,t.title).detail||void 0;return{id:t.name===null?null:t.id,name:be(t),what:r,code:Pe(t,e),title:n,unsure:t.name===null}}function Tn(t,r){let e=new Map,n=new Map;for(let i of t){let s=i.depth??1;i.toId!==r&&(!n.has(i.toId)||s<e.get(i.toId))&&(n.set(i.toId,i),e.set(i.toId,s))}return{rows:Me([...n.values()].map(i=>({edge:i,side:"to"}))),hops:e}}function Sn({rows:t,hops:r},e){return dt(t,e).map(n=>{let i=r.get(n.id);return Cn(n,`${i} ${i===1?"hop":"hops"}`,e)})}var Rn=500,An=3,Cs=2,En=20,Ts=8,U=class extends k{constructor(){super(...arguments);this.entityId="";this.noLineage=!1;this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.pictured=!1;this.subtypes=new Map;this.filters={};this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1,this.pictured=!1,this.filters={},this.subtypes=new Map;let{transport:n,entityId:i}=this;if(!n||!i)return;let s=async(m,b)=>{try{let g=await b();e===this.request&&(this.loaded={...this.loaded,[m]:g})}catch(g){let h=Z(g);e===this.request&&(this.failures={...this.failures,[m]:h})}};s("provenance",async()=>kn(await n.callTool("catalog_get",{id:i,sections:["all"]})));let o=Promise.all([He(m=>n.edgesFrom(i,{maxResults:Rn,cursor:m})),He(m=>n.edgesTo(i,{maxResults:Rn,cursor:m}))]),l=async m=>{let b=await Lt(n,m);e===this.request&&b.size&&(this.subtypes=new Map([...this.subtypes,...b]))},d=async m=>{let b=Me(Ot(m,...await o));return l(b),b};s("depends-on",()=>d("depends-on")),s("used-by",()=>d("used-by")),s("downstream",async()=>{let m=await n.lineage(i,{maxDepth:An});e===this.request&&(this.truncated=m.truncated);let b=Tn(m.chain,i);return l(b.rows),b}),s("drivers",async()=>(await n.driverTree(i)).filter(m=>m.formula).map(m=>({id:null,name:m.name,what:m.formula,mono:!0})))}renderRow(e){let n=e.id===null?null:{name:"entity",id:e.id},i=n?a`<a class="name mono" href=${N(n)}
          @click=${s=>L(this,s,n)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"} ${e.unsure?"unsure":""}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line"><span class="who">${i} ${e.code?a`<erpl-type-badge code=${e.code}></erpl-type-badge>`:c}</span><span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:c}
    </li>`}renderList(e,n){if(!n.length)return a`<p class="muted">None</p>`;let i=this.expanded.has(e)||n.length<=En;return a`<ul>${(i?n:n.slice(0,En)).map(s=>this.renderRow(s))}</ul>
      ${i?c:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${n.length}</button>`}`}renderRelated(e,n,i,s){let o=this.filters[e]??"",l=o?i.filter(d=>Dt(d,this.subtypes,o)):i;return a`${i.length>Ts?a`<input type="search" aria-label="Filter ${n}" placeholder="Filter ${i.length} by name or type"
            .value=${o} @input=${d=>this.filters={...this.filters,[e]:d.target.value}} />`:c}
      ${i.length&&!l.length?a`<p class="muted">No match</p>`:this.renderList(e,s(l))}`}renderSection(e,n,i,s){let o=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${n}></erpl-section-label>
      ${o!==void 0?a`<p class="error" role="alert">Could not load: ${o}</p>`:i===void 0?a`<p class="muted">Loading…</p>`:s(i)}
    </section>`}renderEdges(e,n){return this.renderSection(e,n,this.loaded[e],i=>this.renderRelated(e,n,i,s=>_n(s,this.subtypes)))}renderDownstream(){let e=this.loaded["used-by"]?.length??0;return this.renderSection("downstream","Downstream",this.loaded.downstream,n=>a`${this.renderRelated("downstream","Downstream",n.rows,i=>Sn({rows:i,hops:n.hops},this.subtypes))}
      ${this.truncated?a`<p class="meta">The data flow continues beyond ${An} hops.</p>`:c}
      ${!n.rows.length&&e?a`<p class="meta pointer">No data flows on from here; see Used by (${e}) above.</p>`:c}`)}render(){if(!this.entityId||!this.transport)return c;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,n=>a`<erpl-kv-table .entries=${n}></erpl-kv-table>`)}
      ${this.noLineage?c:a`<section data-section="lineage" ?hidden=${!this.pictured}>
            ${this.pictured?a`<erpl-section-label text="Lineage"></erpl-section-label>`:c}
            <erpl-lineage-graph thumbnail entity-id=${this.entityId} direction="both" depth=${Cs}
              .transport=${this.transport}
              @erpl-graph-state=${n=>this.pictured=n.detail==="ready"}
            ></erpl-lineage-graph>
          </section>`}
      ${this.renderEdges("depends-on","Depends on")} ${this.renderEdges("used-by","Used by")}
      ${this.renderDownstream()}
      ${e?this.renderSection("drivers","Drivers",this.loaded.drivers,n=>this.renderList("drivers",n)):c}`}};U.styles=[T,_`
      :host { display: flex; flex-direction: column; gap: var(--space-sm); min-width: 0; }
      section { --kv-key-width: 80px; padding: var(--space-sm); border: 1px solid var(--line);
        border-radius: var(--radius-md); }
      erpl-section-label { margin-bottom: var(--space-xs); }
      ul { margin: 0; padding: 0; list-style: none; }
      li { padding: 3px 0; overflow-wrap: anywhere; }
      li + li { border-top: 1px solid var(--line); }
      .line { display: flex; justify-content: space-between; align-items: baseline; gap: var(--space-xs); }
      .name { min-width: 0; }
      .unsure { font-style: italic; }
      .what { flex: none; font-size: var(--text-meta-size); color: var(--ink-subtle); }
      .formula .line { display: block; }
      .formula .what { display: block; font-family: var(--font-mono); }
      .error { color: var(--danger); overflow-wrap: anywhere; }
      button { margin-top: var(--space-xs); padding: 0; border: 0; background: none; color: var(--primary);
        font: inherit; cursor: pointer; }
      button:hover { text-decoration: underline; }
      .name erpl-type-badge, li erpl-type-badge { margin-left: 6px; }
      input { width: 100%; margin-bottom: var(--space-xxs); padding: 3px 8px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); color: var(--ink); font: inherit; }
      .who { min-width: 0; }
      .pointer { margin: var(--space-xxs) 0 0; }
    `],p([y({attribute:"entity-id"})],U.prototype,"entityId",2),p([y({type:Boolean,attribute:"no-lineage"})],U.prototype,"noLineage",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],U.prototype,"transport",2),p([v()],U.prototype,"loaded",2),p([v()],U.prototype,"failures",2),p([v()],U.prototype,"expanded",2),p([v()],U.prototype,"truncated",2),p([v()],U.prototype,"pictured",2),p([v()],U.prototype,"subtypes",2),p([v()],U.prototype,"filters",2),U=p([C("erpl-entity-rail")],U);var On={infoarea:["InfoArea","InfoAreas"],package:["Package","Packages"]};function ve(t){if(!t)return"";let r=new Map;for(let e of t.split(",")){let[n,i]=e.split(/:(.*)/s);if(!i||!On[n])return t;r.set(n,[...r.get(n)??[],i])}return[...r].map(([e,n])=>`${On[e][n.length>1?1:0]} ${n.join(", ")}`).join(" · ")}var Ss=100,Rs=50,As=150,Es=30,Pn=new WeakMap,M=class extends k{constructor(){super(...arguments);this.selectedId="";this.domain="";this.query="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.only=null;this.chips=[];this.scope="";this.error="";this.searches=0;this.revealed=""}willUpdate(e){if(e.has("transport")){let n=this.transport&&Pn.get(this.transport);this.types=void 0,this.listings=n?.listings??new Map,this.toggled=n?.toggled??new Set,this.text=n?.text??"",this.only=n?.only??null,this.hits=null,this.chips=[],this.revealed="",this.watch(),this.loadTree(),n&&n.revision!==this.transport?.revision&&this.reread()}e.has("query")&&this.query&&(this.text=this.query.trim()),(e.has("transport")||e.has("domain")||e.has("query"))&&this.text&&this.runSearch()}updated(){if(this.transport){let{text:n,only:i,toggled:s,listings:o}=this;Pn.set(this.transport,{text:n,only:i,toggled:s,listings:o,revision:this.transport.revision})}let{reveal:e}=this;e&&e.id===this.selectedId&&this.revealed!==e.id&&this.types&&!this.text&&(this.revealed=e.id,this.open(e))}async open({id:e,domain:n,objectType:i,objectSubtype:s}){let o=`${n}/${i}`,l=s?`${o}/${s}`:o,d={domain:n,objectType:i,...s&&{objectSubtype:s}},m=new Set(this.toggled).add(o).add(l);m.delete(n),this.toggled=m;for(let b=0;b<Es;b++){let g=this.listings.get(l);if(g?.entities.some(h=>h.id===e)||g?.nextCursor===null||(await this.loadRows(l,d),this.listings.get(l)===g))break}await this.updateComplete,this.renderRoot.querySelector('[aria-current="page"]')?.scrollIntoView?.({block:"nearest"})}watch(){this.unwatch?.(),this.unwatch=this.transport?.onInvalidate?.(()=>{this.loadTree(),this.reread(),this.text&&this.runSearch()})}async reread(){let e=[...this.listings];this.listings=new Map,await Promise.all(e.map(([n,i])=>this.loadRows(n,i.options)))}connectedCallback(){super.connectedCallback(),this.hasUpdated&&this.watch()}disconnectedCallback(){super.disconnectedCallback(),this.unwatch?.(),clearTimeout(this.timer),this.timer=void 0}async attempt(e,n=()=>!0){this.error="";try{await e()}catch(i){n()&&(this.error=i instanceof Error?i.message:String(i))}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[n,i]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=n,this.subtypes=i)})}loadRows(e,n){let i=this.transport;if(i)return this.attempt(async()=>{let s=this.listings.get(e),o=await i.search("",{...n,maxResults:Ss,cursor:s?.nextCursor??void 0});i!==this.transport||this.listings.get(e)!==s||(this.listings=new Map(this.listings).set(e,{entities:[...s?.entities??[],...o.hits.map(l=>l.entity)],nextCursor:o.hasMore?o.nextCursor:null,options:n}))},()=>i===this.transport)}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let n=++this.searches,i=this.transport,s=this.text,o=e?this.hits:null;if(!s||!i){this.hits=null,this.only=null,this.chips=[],this.error="";return}e||this.loadChips(n,i,s),await this.attempt(async()=>{let l=await i.search(s,{domain:this.domain||void 0,objectType:this.only?.objectType,objectSubtype:this.only?.objectSubtype,maxResults:Rs,cursor:o?.nextCursor??void 0});n===this.searches&&(!l.hits.length&&!o&&this.loadScope(i),this.hits={similar:l.hits.length>0&&l.hits.every(d=>d.similar)&&(o?.similar??!0),entities:[...o?.entities??[],...l.hits.map(d=>d.entity)],nextCursor:l.hasMore?l.nextCursor:null,run:n})},()=>n===this.searches)}async loadChips(e,n,i){try{let[s,o]=await Promise.all([n.objectTypes(i),n.objectSubtypes(i)]);if(e!==this.searches)return;let l=b=>b.filter(g=>!this.domain||g.domain===this.domain),d=new Map,m=(b,g,h)=>{let w=Ve(b,h),x=d.get(w)??{objectType:b,objectSubtype:h,count:0};d.set(w,{...x,count:x.count+g})};for(let b of l(s)){let g=o.filter(h=>h.domain===b.domain&&h.objectType===b.objectType);(!Oe.has(b.objectType)||b.count>g.reduce((h,w)=>h+w.count,0))&&m(b.objectType,b.count)}for(let b of l(o))Oe.has(b.objectType)&&m(b.objectType,b.count,b.objectSubtype);this.chips=[...d.values()].sort((b,g)=>+!Oe.has(b.objectType)-+!Oe.has(g.objectType))}catch{e===this.searches&&(this.chips=[])}}async loadScope(e){try{this.scope=ve((await e.stats()).cacheSyncedScope)}catch{this.scope=""}}narrow(e){this.only=e,this.runSearch()}onInput(){this.text=this.input.value.trim(),this.only=null,clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),As)}toggle(e,n){let i=new Set(this.toggled);i.delete(e)||i.add(e),this.toggled=i,n&&i.has(e)&&!this.listings.has(e)&&n()}onKeyDown(e){let n=[...this.renderRoot.querySelectorAll("[data-item]")],i=e.composedPath()[0],s=n.indexOf(i),{key:o}=e;if(o==="ArrowDown")n[Math.min(s+1,n.length-1)]?.focus();else if(o==="ArrowUp"&&s>=0)(n[s-1]??this.input).focus();else if(o==="Enter"&&i===this.input)this.timer!==void 0?this.runSearch():this.hits?.run===this.searches&&this.hits.entities[0]&&V(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&i.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&i.getAttribute("aria-expanded")==="true")i.click();else return;e.preventDefault()}renderRow(e,n,i=!1){let s={name:"entity",id:e.id},{title:o,detail:l,mono:d}=Je(e.technicalName,e.displayName);return a`<a
      class="item row level-${n}"
      data-item
      href=${N(s)}
      aria-current=${e.id===this.selectedId?"page":c}
      @click=${m=>L(this,m,s)}
    >
      <span class="line">
        <span class="label ${d?"mono":""}">${o}</span>
        ${i?a`<erpl-type-badge code=${Ve(e.objectType,e.objectSubtype)}></erpl-type-badge>`:c}
        ${e.isCurated?a`<span class="curated" title="Curated: has business context">Curated</span>`:c}
      </span>
      ${l?a`<span class="meta" title=${l}>${l}</span>`:c}
    </a>`}renderMore(e,n){return a`<button class="item more level-${e}" data-item @click=${n}>Show more</button>`}renderNode(e,n,i,s,o,l){return a`<button
      class="item node level-${s}"
      data-item
      aria-expanded=${String(o)}
      @click=${()=>this.toggle(e,l)}
    >
      <span class="name">${n}</span><span class="meta">${i}</span>
    </button>`}renderListing(e,n,i,s){let o=this.listings.get(e);if(!o)return c;let l=s?o.entities.filter(s):o.entities;return a`${l.map(d=>this.renderRow(d,i))}
    ${o.nextCursor!==null?this.renderMore(i,()=>this.loadRows(e,n)):c}`}renderType({domain:e,objectType:n,count:i}){let s=`${e}/${n}`,o=this.toggled.has(s),l={domain:e,objectType:n},d=this.subtypes.filter(g=>g.domain===e&&g.objectType===n),m=i>d.reduce((g,h)=>g+h.count,0),b=m?()=>this.loadRows(s,l):void 0;return a`${this.renderNode(s,n,i,1,o,b)}
    ${o?a`${d.map(g=>{let h=`${s}/${g.objectSubtype}`,w={...l,objectSubtype:g.objectSubtype},x=this.toggled.has(h);return a`${this.renderNode(h,g.objectSubtype,g.count,2,x,()=>this.loadRows(h,w))}
          ${x?this.renderListing(h,w,3):c}`})}
        ${m?this.renderListing(s,l,2,g=>!g.objectSubtype):c}`:c}`}renderTree(){if(!this.types)return c;let e=this.types.filter(n=>!this.domain||n.domain===this.domain);return e.length?[...new Set(e.map(n=>n.domain))].map(n=>{let i=e.filter(l=>l.domain===n),s=!this.toggled.has(n),o=i.reduce((l,d)=>l+d.count,0);return a`${this.renderNode(n,n,o,0,s)}
      ${s?i.map(l=>this.renderType(l)):c}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderChips(){if(this.chips.length<2&&!this.only)return c;let e=(n,i)=>n?.objectType===i.objectType&&n?.objectSubtype===i.objectSubtype;return a`<div class="chips" role="group" aria-label="Narrow to a type">
      <button type="button" aria-pressed=${String(!this.only)} @click=${()=>this.narrow(null)}>All</button>
      ${this.chips.map(n=>a`<button type="button" aria-pressed=${String(e(this.only,n))}
          @click=${()=>this.narrow(n)}>${Ve(n.objectType,n.objectSubtype)} ${n.count}</button>`)}
    </div>`}renderNoHits(){return a`<div class="note">
      <p>Nothing matches “${this.text}”.</p>
      <ul class="tips">
        <li>Search finds technical names by any part, words of descriptions, business context and field
          texts, and close misspellings.</li>
        <li>Try part of the technical name, fewer words, or another word.</li>
        <li>Or clear the box and browse the tree.</li>
      </ul>
      ${this.scope?a`<p>Only what was synced is here: ${this.scope}.</p>`:c}
    </div>`}renderHits(e){return a`${this.renderChips()}
    ${e.similar?a`<p class="note">No exact match for “${this.text}”. Similar names:</p>`:c}
    ${e.entities.length?e.entities.map(n=>this.renderRow(n,0,!0)):this.renderNoHits()}
    ${e.nextCursor!==null?this.renderMore(0,()=>this.runSearch(!0)):c}`}render(){return a`<div class="top">
        <input
          type="search"
          .value=${this.text}
          placeholder="Search catalog…"
          aria-label="Search catalog"
          autocomplete="off"
          spellcheck="false"
          @input=${this.onInput}
          @keydown=${this.onKeyDown}
        />
      </div>
      ${this.domain?a`<div class="scope">
            <erpl-section-label text=${this.domain}></erpl-section-label>
            <a href=${N({name:"discover"})} @click=${e=>L(this,e,{name:"discover"})}>All domains</a>
          </div>`:c}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};M.styles=[T,_`
      :host { display: flex; flex-direction: column; overflow: hidden; }
      .top { padding: var(--space-md) var(--space-sm) var(--space-xs); }
      .scope { display: flex; align-items: baseline; justify-content: space-between; padding: 0 var(--space-sm) var(--space-xs); }
      input {
        width: 100%;
        padding: 6px 10px;
        border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm);
        background: var(--canvas-bg);
        color: var(--ink);
        font: inherit;
      }
      .list { flex: 1; overflow: auto; padding: 0 var(--space-xs) var(--space-md); }
      .item {
        display: flex;
        align-items: center;
        gap: 6px;
        width: 100%;
        padding: 4px var(--space-xs);
        border: 0;
        border-radius: var(--radius-xs);
        background: none;
        color: var(--ink);
        font: inherit;
        text-align: left;
        text-decoration: none;
        cursor: pointer;
      }
      .item:hover { background: var(--inset-bg); text-decoration: none; }
      .node::before { content: '▸'; width: 10px; color: var(--ink-subtle); }
      .node[aria-expanded='true']::before { content: '▾'; }
      .name { flex: 1; }
      .row { display: block; overflow: hidden; }
      .row > span { display: block; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
      .row[aria-current='page'] { background: var(--primary-nav); }
      .row[aria-current='page'] .mono { color: var(--primary); font-weight: 600; }
      .row[aria-current='page'] .meta { color: var(--ink-muted); }
      .more { color: var(--primary); }
      .level-1 { padding-left: 20px; }
      .level-2 { padding-left: 32px; }
      .level-3 { padding-left: 44px; }
      .row .line { display: flex; align-items: center; gap: 6px; }
      .line .label { min-width: 0; overflow: hidden; text-overflow: ellipsis; }
      .curated { flex: none; font-size: 10px; font-weight: 600; color: var(--success); }
      .chips { display: flex; flex-wrap: wrap; gap: var(--space-xxs); padding: 0 var(--space-xs) var(--space-xs); }
      .chips button { padding: 1px 8px; border: 1px solid var(--line-strong); border-radius: 999px;
        background: none; color: var(--ink-muted); font: inherit; font-size: var(--text-meta-size); cursor: pointer; }
      .chips button[aria-pressed='true'] { border-color: var(--primary); color: var(--primary); font-weight: 600; }
      .tips { margin: var(--space-xxs) 0; padding-left: var(--space-md); }
      .note { padding: var(--space-xs); color: var(--ink-subtle); }
      .error { padding: var(--space-xs); color: var(--danger); overflow-wrap: anywhere; }
    `],p([y({attribute:"selected-id"})],M.prototype,"selectedId",2),p([y()],M.prototype,"domain",2),p([y()],M.prototype,"query",2),p([y({attribute:!1})],M.prototype,"reveal",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],M.prototype,"transport",2),p([v()],M.prototype,"types",2),p([v()],M.prototype,"subtypes",2),p([v()],M.prototype,"toggled",2),p([v()],M.prototype,"listings",2),p([v()],M.prototype,"text",2),p([v()],M.prototype,"hits",2),p([v()],M.prototype,"only",2),p([v()],M.prototype,"chips",2),p([v()],M.prototype,"scope",2),p([v()],M.prototype,"error",2),p([Lr("input")],M.prototype,"input",2),M=p([C("erpl-catalog-explorer")],M);var je=class extends k{willUpdate(r){r.has("transport")&&this.load()}async load(){this.stats=void 0;try{this.stats=await this.transport?.stats()}catch{}}render(){let r=this.stats,e=ve(r?.cacheSyncedScope);return a`
      <p class="muted">Select an object to see its details.</p>
      <p>This catalog is a local, read-only copy of the metadata of your SAP system: what each object is,
        where its data comes from, what uses it, and the business context added here.</p>
      ${r?a`<p class="muted">${r.entityCount} objects${r.systemSid?` from ${r.systemSid}`:""}${e?` · synced: ${e}`:c}</p>`:c}
      <erpl-section-label text="Glossary"></erpl-section-label>
      <dl>
        ${lr.map(n=>a`<dt><erpl-type-badge code=${n.code}></erpl-type-badge></dt><dd>${n.meaning}</dd>`)}
      </dl>`}};je.styles=[T,_`
      :host { max-width: 640px; padding: var(--space-page-padding); }
      p { margin-bottom: var(--space-sm); }
      erpl-section-label { margin: var(--space-lg) 0 var(--space-xs); }
      dl { display: grid; grid-template-columns: 80px minmax(0, 1fr); gap: var(--space-xs) var(--space-sm); margin: 0; }
      dd { margin: 0; color: var(--ink-muted); }
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],je.prototype,"transport",2),p([v()],je.prototype,"stats",2),je=p([C("erpl-catalog-start")],je);var Os=320,Ps=1100,te=class extends k{constructor(){super();this.selectedId="";this.domain="";this.browsing=!1;this.explorer=new oe({name:"width.explorer",initial:276,min:200,max:()=>Math.min(560,this.room-(window.innerWidth>=Ps?this.rail.min:0))});this.rail=new oe({name:"width.rail",initial:300,min:220,max:()=>Math.min(window.innerWidth*.6,this.room-(this.explorer.collapsed?0:this.explorer.size))});new ge(this,[this.explorer,this.rail]),this.addEventListener(Tt,e=>this.shown=e.detail)}get room(){return(this.clientWidth||window.innerWidth)-Os-2}willUpdate(e){e.has("selectedId")&&(this.browsing=!1)}updated(){this.style.setProperty("--explorer-width",`${this.explorer.collapsed?0:this.explorer.size}px`),this.style.setProperty("--rail-width",`${this.rail.collapsed?0:this.rail.size}px`),this.toggleAttribute("data-explorer-collapsed",this.explorer.collapsed),this.toggleAttribute("data-rail-collapsed",this.rail.collapsed)}renderMissing(){let e={name:"discover"};return a`<a href=${N(e)} @click=${n=>L(this,n,e)}>Back to Discover</a>`}render(){let e=this.shown?.id===this.selectedId?this.shown.entity:void 0,n=e===null;return a`${this.selectedId?a`<button type="button" class="browse" aria-expanded=${String(this.browsing)}
            @click=${()=>this.browsing=!this.browsing}>${this.browsing?"Hide":"Browse"} catalog</button>`:c}
      <erpl-catalog-explorer
        class=${this.browsing?"open":""}
        selected-id=${this.selectedId}
        domain=${this.domain}
        .reveal=${e??void 0}
        .transport=${this.transport}
      ></erpl-catalog-explorer>
      <erpl-splitter label="Resize catalog explorer" collapsible="catalog explorer" .panel=${this.explorer}
        .now=${this.explorer.size} .limit=${this.explorer.max}></erpl-splitter>
      ${this.selectedId?a`<div class="detail ${n?"alone":""}">
            <main>
              <erpl-entity-page entity-id=${this.selectedId} .transport=${this.transport}>
                <div slot="missing">${this.renderMissing()}</div>
              </erpl-entity-page>
            </main>
            ${n?c:a`<erpl-splitter label="Resize details panel" pane="after" collapsible="details panel"
                  .panel=${this.rail} .now=${this.rail.size} .limit=${this.rail.max}></erpl-splitter><aside>
                  <erpl-entity-rail entity-id=${this.selectedId} .transport=${this.transport}></erpl-entity-rail>
                </aside>`}
          </div>`:a`<erpl-catalog-start class="home detail alone" .transport=${this.transport}></erpl-catalog-start>`}`}};te.styles=[T,_`
      :host {
        display: grid;
        grid-template-columns: var(--explorer-width, 276px) 1px minmax(0, 1fr);
        grid-template-rows: minmax(0, 1fr);
        height: 100%;
        min-height: 0;
      }
      erpl-catalog-explorer { min-width: 0; min-height: 0; }
      /* The entity and its rail scroll as one: one scroll bar, not two. */
      .detail {
        display: grid;
        grid-template-columns: minmax(0, 1fr) 1px var(--rail-width, 300px);
        grid-template-rows: minmax(100%, auto);
        min-width: 0;
        min-height: 0;
        overflow: auto;
      }
      .detail.alone { grid-template-columns: minmax(0, 1fr); }
      main, aside { min-width: 0; min-height: 0; }
      erpl-entity-page { height: auto; overflow: visible; }
      aside { padding: var(--space-page-padding); }
      .home { display: block; min-width: 0; overflow: auto; }
      .browse { display: none; }
      /* A folded panel is out of sight and out of the tab order. */
      @media (min-width: 900px) {
        :host([data-explorer-collapsed]) erpl-catalog-explorer { visibility: hidden; overflow: hidden; }
      }
      @media (min-width: 1100px) {
        :host([data-rail-collapsed]) aside { visibility: hidden; overflow: hidden; height: 0; padding: 0; }
      }
      /* The rail moves under the page. */
      @media (max-width: 1099px) {
        .detail { display: block; }
        aside { border-top: 1px solid var(--line); }
        .detail > erpl-splitter { display: none; }
      }
      /* The explorer and the entity take turns. */
      @media (max-width: 899px) {
        :host { grid-template-columns: minmax(0, 1fr); }
        :host > erpl-splitter { display: none; }
        :host([selected-id]:not([selected-id=''])) { grid-template-rows: auto minmax(0, 1fr); }
        :host([selected-id]:not([selected-id=''])) erpl-catalog-explorer:not(.open) { display: none; }
        .home { display: none; }
        .browse { display: block; padding: var(--space-xs) var(--space-md); border: 0;
          border-bottom: 1px solid var(--line); background: none; color: var(--primary); font: inherit;
          text-align: left; cursor: pointer; }
        erpl-catalog-explorer.open { max-height: 60vh; border-bottom: 1px solid var(--line); }
      }
    `],p([y({attribute:"selected-id",reflect:!0})],te.prototype,"selectedId",2),p([y()],te.prototype,"domain",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],te.prototype,"transport",2),p([v()],te.prototype,"shown",2),p([v()],te.prototype,"browsing",2),te=p([C("erpl-discover")],te);var Nn=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"csv",title:"CSV",badge:"table",text:"One row per object, for a spreadsheet."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],Mn=(t,r)=>t.includes(r)?t:[...t,r].sort(fe);function Dn(t,r,e=[]){let n=new Map,i={key:"all",name:"Whole catalog",kind:"all",sid:"",sids:[],domains:[],count:0,members:0},s=(l,d,m,b)=>{l.domains=Mn(l.domains,d),m&&(l.sids=Mn(l.sids,m)),l.sid=l.sids.length===1?l.sids[0]:"",l.count+=b,l.members+=b};for(let l of t){let d=f(l.domain)??"",m=f(l.system_sid)??"",b=typeof l.count=="number"?l.count:1;s(i,d,m,b);let g=f(l.package_or_infoarea);if(!g)continue;let h=d==="BW"?"infoarea":"package",w=`${h} ${r?m:""} ${g}`,x=n.get(w);x||n.set(w,x={key:w,name:g,kind:h,sid:"",sids:[],domains:[],count:0,members:0}),s(x,d,m,b)}for(let l of e){let d=r?f(l.system_sid)??"":"",m=n.get(`${f(l.kind)} ${d} ${f(l.package_or_infoarea)}`);m&&typeof l.total=="number"&&typeof l.members=="number"&&(m.count+=l.total-l.members)}let o=[...n.values()].sort((l,d)=>fe(l.domains[0],d.domains[0])||fe(l.name,d.name)||fe(l.sid,d.sid));return i.count?[...o,i]:o}function Ln(t){let r=t.next_cursor;return{hits:$(t.hits),next:t.has_more===!0&&typeof r=="number"?r:null}}var jn=t=>/^[\w./-]+$/.test(t)?t:`'${t.replaceAll("'","'\\''")}'`;function In(t,r,e){let n=t.kind==="infoarea"?"--infoarea":"--package";return`erpl-adt catalog build --sid ${jn(r||"<SID>")} ${n} ${jn(t.name)} --format ${e}`}var Ms=1e3,cr=class{constructor(){this.lists=new Map;this.warnings=new Set}add(r){let e=JSON.parse(r);if(!j(e))throw new Error("the server sent no JSON document");this.head??=e;for(let[n,i]of Object.entries(e)){if(!Array.isArray(i)){this.head[n]||(this.head[n]=i);continue}if(n in this.head||(this.head[n]=[]),n==="warnings"){i.forEach(o=>this.warnings.add(String(o)));continue}let s=this.lists.get(n)??[];this.lists.set(n,s),i.length&&s.push(JSON.stringify(i).slice(1,-1))}}text(){let r=[...this.warnings].filter(n=>!(n.startsWith("tables is empty")&&this.lists.get("tables")?.length));return`{${Object.entries(this.head??{}).map(([n,i])=>{let s=n==="warnings"?JSON.stringify(r):Array.isArray(i)?`[${(this.lists.get(n)??[]).join(",")}]`:JSON.stringify(i);return`${JSON.stringify(n)}:${s}`}).join(",")}}`}};async function Bn(t,r,e,n){let i=r.format==="json"||r.format==="openmetadata",s=new cr,o=[],l=0,d,m;for(;;){let b=await t({...r,...e&&{limit:Ms},...l&&{offset:l}});m??=b;let g=typeof b.entity_count=="number"?b.entity_count:void 0;g!==void 0&&(d=(d??0)+g);let h=b.truncated===!0&&e?b.next_offset:void 0,w=typeof h=="number"&&h>l;if(b.truncated===!0&&!w)throw new Error(`the server sent only ${d} of ${b.total_entities} objects; narrow the scope`);let x=String(b.text??"");if(!w&&!l?o.push(x):i?s.add(x):o.push(l?x.slice(x.indexOf(`
`)+1):x),!w)break;l=h,n(d??l,Number(b.total_entities))}return{text:i&&l?s.text():o.join(""),filename:f(m.filename),mimeType:f(m.mime_type),count:d}}var js=500,Ns={infoarea:"InfoArea",package:"Package",all:"all objects, also those without package or InfoArea"};function Ds(t,r,e){let n=URL.createObjectURL(new Blob([r],{type:e})),i=document.createElement("a");i.href=n,i.download=t,i.click(),setTimeout(()=>URL.revokeObjectURL(n))}var B=class extends k{constructor(){super(...arguments);this.entityId="";this.curation=!0;this.saving=!1;this.progress="";this.error="";this.bySystem=!1;this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async hits(e){if((await e.toolArguments?.("catalog_stats").catch(()=>[]))?.includes("scopes")){let o=await e.callTool("catalog_stats",{scopes:!0});return{hits:$(o.scopes),totals:$(o.scope_totals)}}let i=[],s;do{let o=Ln(await e.callTool("catalog_search",{query:"",max_results:js,cursor:s}));i.push(...o.hits),s=o.next??void 0}while(s!==void 0&&e===this.transport);return{hits:i}}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let{hits:n,totals:i}=await this.hits(e);if(e!==this.transport)return;let s=await e.toolArguments?.("catalog_export").catch(()=>[]);this.bySystem=!!s?.includes("system_sid");let o=Dn(n,this.bySystem,i);await this.preselect(e,o),this.scopes=o}catch(n){e===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}async preselect(e,n){if(this.entityId)try{let i=await e.getEntity(this.entityId),s=i?.domain==="BW"?"infoarea":"package",o=i&&n.find(l=>l.name===i.packageOrInfoarea&&l.kind===s);o&&(this.selected=o.key)}catch{}}async download(e){let n=this.transport;if(!(!n||this.saving)){this.saving=!0,this.outcome=void 0;try{let i=this.format,s=await n.toolArguments?.("catalog_export").catch(()=>[]),o=i!=="mermaid"&&!!s?.includes("limit")&&s.includes("offset"),l=await Bn(x=>n.callTool("catalog_export",x),{...e.kind!=="all"&&{scope:{[e.kind]:e.name}},...this.bySystem&&e.kind!=="all"&&e.sid&&{system_sid:e.sid},format:i,include_curation:this.curation,max_chars:0},o,(x,P)=>this.progress=` ${x} of ${P}`),d=l.count,m=e.kind==="all"?"catalog":`catalog-${e.name}`,b=l.filename??`${m}.${i}`,g=l.text,h=b;n.saveFile?h=await n.saveFile(b,g):Ds(b,g,l.mimeType??"text/plain");let w=d===void 0?"":` with ${d} ${d===1?"object":"objects"}`;this.outcome=h===null?{ok:!0,text:"Not saved"}:{ok:!0,text:`Saved ${h}${w}`}}catch(i){let s=i instanceof Error?i.message:String(i);this.outcome={ok:!1,text:/unknown tool|tool not found/i.test(s)?"This server cannot export the catalog itself; update erpl-adt, or use the command below.":`Export failed: ${s}`}}finally{this.saving=!1,this.progress=""}}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,n){let i=new Set(e.flatMap(s=>s.sids)).size>1;return a`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${e.map(s=>a`<label class="scope ${s.kind==="all"?"whole":""}">
            <input
              type="radio"
              name="scope"
              .value=${s.key}
              .checked=${s.key===n.key}
              @change=${()=>{this.selected=s.key,this.copied="no",this.outcome=void 0}}
            />
            <span class="name ${s.kind==="all"?"":"mono"}">${s.name}</span>
            <span class="meta">${Ns[s.kind]}</span>
            <span class="meta">${s.domains.join(", ")}</span>
            <span class="meta">${s.count} ${s.count===1?"object":"objects"}${s.count>s.members?`, ${s.members} listed in it`:""}</span>
            ${i?a`<span class="meta mono">${s.sid||(s.sids.length>1?"all systems":"")}</span>`:c}
          </label>`)}
      </div>
    </section>`}renderFormats(){return a`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${Nn.map(e=>a`<label class="tile">
            <input
              type="radio"
              name="format"
              .value=${e.key}
              .checked=${e.key===this.format}
              @change=${()=>{this.format=e.key,this.copied="no",this.outcome=void 0}}
            />
            <div class="top"><span class="title">${e.title}</span><erpl-pill>${e.badge}</erpl-pill></div>
            <p class="muted">${e.text}</p>
          </label>`)}
      </div>
    </section>`}noTables(e){return this.format==="openmetadata"&&!e.domains.some(n=>n==="DDIC"||n==="CDS")}renderDownload(e){let n=this.noTables(e);return a`<section>
      <erpl-section-label text="Download"></erpl-section-label>
      <label class="curation">
        <input type="checkbox" .checked=${this.curation}
          @change=${i=>this.curation=i.target.checked} />
        Include business context (definitions, owners, confidentiality)
      </label>
      <div class="go">
        <button type="button" class="download primary" ?disabled=${n||this.saving}
          @click=${()=>void this.download(e)}>${this.saving?`Exporting…${this.progress}`:"Download"}</button>
        ${this.outcome?a`<span role=${this.outcome.ok?"status":"alert"} class=${this.outcome.ok?"muted":"warn"}>
              ${this.outcome.text}</span>`:c}
      </div>
      ${n?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:c}
    </section>`}renderCommand(e){if(this.format==="csv"||e.kind==="all")return c;let n=e.sid||this.typedSid,i=In(e,n,this.format);return a`<section>
      <erpl-section-label text="Reproduce from SAP"></erpl-section-label>
      ${e.sid?c:a`<div class="system">
            <label for="sid">System ID</label>
            <input
              id="sid"
              class="sid mono"
              maxlength="3"
              size="3"
              autocomplete="off"
              spellcheck="false"
              placeholder="A4H"
              .value=${this.typedSid}
              @input=${s=>{let o=s.target;this.typedSid=o.value.trim().toUpperCase(),this.copied="no"}}
            />
          </div>`}
      <div class="command">
        <code class="mono">${i}</code>
        <button type="button" class="primary" ?disabled=${!n} @click=${()=>this.copy(i)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:c}
      <p class="note meta">
        This reads the system again and leaves out what was added here. Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let e=this.scopes,n=e?.find(i=>i.key===this.selected)??e?.[0];return a`
      <erpl-page-header title="Export" subtitle="Download what the catalog holds"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${e&&n?[this.renderScopes(e,n),this.renderFormats(),this.renderDownload(n),this.renderCommand(n)]:c}
      ${e&&!n?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:c}
      ${this.transport&&!e&&!this.error?a`<p class="meta">Loading…</p>`:c}
    `}};B.styles=[T,Q,_`
      :host { padding: var(--space-lg) var(--space-xl); }
      section { margin-top: var(--space-lg); }
      erpl-section-label { margin-bottom: var(--space-xs); }
      input[type="radio"] { position: absolute; opacity: 0; pointer-events: none; }
      label { position: relative; cursor: pointer; }
      label:has(:checked) { background: var(--primary-soft); }
      label:has(:focus-visible) { outline: 2px solid var(--primary); outline-offset: -2px; }
      .scopes { max-height: 280px; overflow-y: auto; border-block: 1px solid var(--line); }
      .scope { display: flex; align-items: center; gap: var(--space-sm); min-height: 34px; padding: 5px var(--space-sm); }
      .scope + .scope { border-top: 1px solid var(--line); }
      .scope:hover { background: var(--inset-bg); }
      .scope:has(:checked) { background: var(--primary-soft); box-shadow: inset 2px 0 0 var(--primary); }
      .scope:has(:checked) .meta { color: var(--ink-muted); }
      .name { flex: 1; min-width: 0; overflow-wrap: anywhere; }
      .tiles { display: grid; grid-template-columns: repeat(auto-fit, minmax(220px, 1fr)); gap: var(--space-sm); }
      .tile { display: block; padding: var(--space-md); border: 1px solid var(--line-strong); border-radius: var(--radius-md); }
      .tile:has(:checked) { border-color: var(--primary); box-shadow: 0 0 0 1px var(--primary); }
      .top { display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; gap: var(--space-xs); }
      .title { font-weight: 600; }
      .tile p { margin-top: var(--space-xs); }
      .command {
        display: flex;
        align-items: center;
        gap: var(--space-sm);
        padding: var(--space-xs) var(--space-xs) var(--space-xs) var(--space-sm);
        background: var(--inset-bg);
        border: 1px solid var(--line);
        border-radius: var(--radius-sm);
      }
      code { flex: 1; min-width: 0; overflow-wrap: anywhere; user-select: all; }
      button {
        flex: none;
        padding: 5px var(--space-md);
        border: 0;
        border-radius: var(--radius-sm);
        background: var(--primary);
        color: var(--on-primary);
        font: inherit;
        font-weight: 600;
        cursor: pointer;
      }
      button:hover:not(:disabled) { background: var(--primary-hover); }
      button:disabled { opacity: 0.5; cursor: default; }
      .system { display: flex; align-items: center; gap: var(--space-sm); margin-bottom: var(--space-xs); }
      .system label { cursor: text; }
      .sid {
        width: 80px;
        padding: 4px var(--space-xs);
        border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm);
        background: var(--canvas-bg);
        color: var(--ink);
      }
      .note { margin-top: var(--space-xs); }
      .warn { color: var(--warning-ink); }
      .curation, .curation:has(:checked) { display: flex; align-items: center; gap: var(--space-xs); background: none; }
      .go { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-sm); margin-top: var(--space-sm); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],B.prototype,"transport",2),p([y({attribute:"entity-id"})],B.prototype,"entityId",2),p([v()],B.prototype,"curation",2),p([v()],B.prototype,"saving",2),p([v()],B.prototype,"progress",2),p([v()],B.prototype,"outcome",2),p([v()],B.prototype,"scopes",2),p([v()],B.prototype,"error",2),p([v()],B.prototype,"selected",2),p([v()],B.prototype,"format",2),p([v()],B.prototype,"typedSid",2),p([v()],B.prototype,"copied",2),B=p([C("erpl-feed-export")],B);var We=(t,r,e=!1)=>r?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${t}</span>`:a`<span class=${e?"mono":""}>${t}</span>`,pr=t=>({rows:Me(t),last:dr,lastHeader:"Relationship"});function It(t,r,e){let n=new Map;for(let i of t){let s=r==="from"?i.fromId:i.toId;n.set(s,Math.min(n.get(s)??1/0,i.depth??0))}return Me(t.map(i=>({edge:i,side:r}))).map(i=>({row:i,hops:e(n.get(i.id))}))}function ur(t){let r=new Map(t.map(({row:e,hops:n})=>[e,n]));return{rows:[...r.keys()],last:e=>r.get(e),lastHeader:"Hops"}}var zn=t=>ur(It(t,"from",String)),Fn=t=>ur(It(t,"to",String)),Un=(t,r)=>ur([...It(t,"from",e=>`${e} up`),...It(r,"to",e=>`${e} down`)]);function qn(t,r,e,n){let i=e?t.rows.filter(s=>Dt(s,r,e)):t.rows;return{header:["Name","Type","Description",t.lastHeader],columns:[3,1,4,2],rows:dt(i,r).map(s=>{let o=s.name===null?"Not in the catalog":be(s)===s.name?s.title??"":s.name;return{id:`${s.side} ${s.id}`,cells:[We(be(s),s.unsure,s.name!==null),We(a`<erpl-type-badge code=${Pe(s,r)}></erpl-type-badge>`,s.unsure),We(o,s.unsure),We(t.last(s),s.unsure)],...s.name===null?{}:{onClick:()=>n(s.id)}}})}}function Hn(t){return{header:["Field","Formula"],columns:[1,3],rows:t.map(r=>({id:r.name,cells:[We(r.name,!1,!0),We(r.formula,!1,!0)]}))}}var Ls=8,mr={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},upstream:{label:"Upstream",empty:"Nothing upstream of this entity"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},lineage:{label:"Lineage",empty:"No data flow is recorded for this entity"},drivers:{label:"Drivers",empty:"No calculated fields"}},ct=t=>t.out!==null||t.in!==null,Is={graph:"Graph",table:"Table"},D=class extends k{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.view="";this.direction="both";this.depth=5;this.failure="";this.moreFailure="";this.loadingMore=!1;this.subtypes=new Map;this.needle="";this.users="";this.headerRequest=0;this.request=0}get current(){return ce.includes(this.lens)?this.lens:"used-by"}get isFlow(){return this.current==="upstream"||this.current==="downstream"||this.current==="lineage"}get shownAs(){return this.view==="table"?"table":"graph"}willUpdate(e){let n=e.has("entityId")||e.has("transport");n&&this.loadEntity(),(n||["lens","direction","depth"].some(i=>e.has(i)))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let n=await this.transport.getEntity(this.entityId);if(e!==this.headerRequest)return;this.entity=n,n&&Re(this,me,{title:n.technicalName})}catch{}}async fetch(e,n){let i=this.entityId;switch(n){case"used-by":case"depends-on":return{lens:n,...await this.page(e,n)};case"upstream":return{lens:n,lineage:await e.lineage(i,{maxDepth:this.depth,direction:"up"})};case"downstream":return{lens:n,lineage:await e.lineage(i,{maxDepth:this.depth})};case"lineage":{let s=d=>this.direction==="both"||this.direction===d?e.lineage(i,{maxDepth:this.depth,...d==="up"&&{direction:d}}):Promise.resolve(null),[o,l]=await Promise.all([s("up"),s("down")]);return{lens:n,up:o,down:l}}case"drivers":return{lens:n,fields:await e.driverTree(i)}}}async page(e,n,i){let s=this.entityId,o={edges:[],hasMore:!1,nextCursor:null},l=(b,g)=>g===null?Promise.resolve(o):b(g),d=i,m=[];do{let[b,g]=await Promise.all([l(h=>e.edgesFrom(s,h===void 0?{}:{cursor:h}),d?.out),l(h=>e.edgesTo(s,h===void 0?{}:{cursor:h}),d?.in)]);d={out:b.nextCursor,in:g.nextCursor},m=Ot(n,b.edges,g.edges)}while(!m.length&&ct(d));return{neighbors:m,next:d}}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,this.needle="",this.users="",!(!this.transport||!this.entityId))try{let n=await this.fetch(this.transport,this.current);if(e!==this.request)return;this.data=n,this.complete(this.transport,n,e)}catch(n){e===this.request&&(this.failure=Z(n))}}listed(e){switch(e.lens){case"used-by":case"depends-on":return pr(e.neighbors);case"upstream":return zn(e.lineage.chain);case"downstream":return Fn(e.lineage.chain);case"lineage":return Un(e.up?.chain??[],e.down?.chain??[]);case"drivers":return null}}async complete(e,n,i){let s=await Lt(e,this.listed(n)?.rows??[]);if(i===this.request&&s.size&&(this.subtypes=new Map([...this.subtypes,...s])),!(n.lens!=="downstream"||n.lineage.chain.length))try{let{neighbors:o,next:l}=await this.page(e,"used-by");i===this.request&&(this.users=`${pr(o).rows.length}${ct(l)?"+":""}`)}catch{}}async loadMore(){let e=this.data;if(!this.transport||!e||!("neighbors"in e)||!ct(e.next)||this.loadingMore)return;let n=this.request;this.loadingMore=!0,this.moreFailure="";try{let i=await this.page(this.transport,e.lens,e.next);if(n!==this.request)return;this.data={lens:e.lens,neighbors:[...e.neighbors,...i.neighbors],next:i.next},this.complete(this.transport,this.data,n)}catch(i){n===this.request&&(this.moreFailure=Z(i))}n===this.request&&(this.loadingMore=!1)}show(e,n=this.view){this.lens=e,this.view=n,V(this,{name:"relate",id:this.entityId,lens:e,...n&&{view:n}})}async onViewKey(e){e.key!=="ArrowRight"&&e.key!=="ArrowLeft"||(e.preventDefault(),e.stopPropagation(),this.show(this.current,this.shownAs==="graph"?"table":"graph"),await this.updateComplete,this.renderRoot.querySelector('.views [aria-selected="true"]')?.focus())}async onTabKey(e){let n=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!n)return;e.preventDefault();let i=ce[(ce.indexOf(this.current)+n+ce.length)%ce.length];this.show(i),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return c;let n={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${N(n)} @click=${i=>L(this,i,n)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){if(e.lens==="drivers")return Hn(e.fields);let n=i=>V(this,{name:"entity",id:i});return qn(this.listed(e),this.subtypes,this.needle,n)}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:c;let n=this.table(e),s=this.listed(e)?.rows.length??0,o="neighbors"in e&&ct(e.next);return a`
      ${s>Ls?a`<input type="search" aria-label="Filter the list" placeholder="Filter ${o?`the ${s} loaded`:s} by name or type"
            .value=${this.needle} @input=${l=>this.needle=l.target.value} />`:c}
      ${At(e.lens,a`<erpl-divided-table .header=${n.header} .columns=${n.columns} .rows=${n.rows}
          empty-text=${this.needle?o?`No match in the ${s} loaded`:"No match":mr[e.lens].empty}></erpl-divided-table>`)}
      ${this.users?a`<p class="after">No data flows on from here.
            <button type="button" class="link" @click=${()=>this.show("used-by")}>See Used by (${this.users})</button></p>`:c}
      ${(e.lens==="upstream"||e.lens==="downstream")&&e.lineage.truncated||e.lens==="lineage"&&(e.up?.truncated||e.down?.truncated)?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:c}
      ${"neighbors"in e&&ct(e.next)?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:c}
          </div>`:c}
    `}renderViews(){return this.isFlow?a`<div class="views" role="tablist" aria-label="View" @keydown=${this.onViewKey}>
      ${tr.map(e=>a`<button role="tab" aria-selected=${String(e===this.shownAs)}
          tabindex=${e===this.shownAs?"0":"-1"} @click=${()=>this.show(this.current,e)}>
          ${Is[e]}</button>`)}
    </div>`:c}renderPanel(){return!this.isFlow||this.shownAs==="table"?this.renderLens():a`<erpl-lineage-graph resizable entity-id=${this.entityId} depth=${this.depth}
      direction=${this.current==="downstream"?"down":this.current==="upstream"?"up":this.direction} .transport=${this.transport}>
      <div slot="fallback">${this.renderLens()}</div>
    </erpl-lineage-graph>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar">
        <div role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
          ${ce.map(n=>a`<button role="tab" aria-selected=${String(n===e)}
              tabindex=${n===e?"0":"-1"} @click=${()=>this.show(n)}>${mr[n].label}</button>`)}
        </div>
        ${this.renderViews()}
      </div>
      <div role="tabpanel" aria-label=${mr[e].label}>${this.renderPanel()}</div>
    `}};D.styles=[T,_`
      .subtitle { margin-top: var(--space-xxs); color: var(--ink-muted); overflow-wrap: anywhere; }
      .toolbar { display: flex; flex-wrap: wrap; gap: var(--space-xs); margin: var(--space-md) 0;
        padding: var(--space-xs) 0; border-block: 1px solid var(--line); }
      button { height: 28px; padding: 0 var(--space-sm); border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); color: var(--ink); font: inherit;
        cursor: pointer; }
      button:hover:not(:disabled) { background: var(--inset-bg); }
      button[aria-selected='true'] { border-color: var(--primary); color: var(--primary); font-weight: 600; }
      .toolbar > div { display: flex; flex-wrap: wrap; gap: var(--space-xs); }
      .views { margin-left: auto; }
      .after { margin-top: var(--space-sm); display: flex; flex-wrap: wrap; align-items: center;
        gap: var(--space-sm); }
      .note { color: var(--ink-muted); }
      .error { color: var(--danger); }
      input { width: 100%; max-width: 320px; margin-bottom: var(--space-xs); padding: 4px 8px;
        border: 1px solid var(--line-strong); border-radius: var(--radius-sm); background: var(--canvas-bg);
        color: var(--ink); font: inherit; }
      .link { height: auto; padding: 0; border: 0; color: var(--primary); }
    `],p([y({attribute:"entity-id"})],D.prototype,"entityId",2),p([y()],D.prototype,"lens",2),p([y()],D.prototype,"view",2),p([y()],D.prototype,"direction",2),p([y({type:Number})],D.prototype,"depth",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],D.prototype,"transport",2),p([v()],D.prototype,"entity",2),p([v()],D.prototype,"data",2),p([v()],D.prototype,"failure",2),p([v()],D.prototype,"moreFailure",2),p([v()],D.prototype,"loadingMore",2),p([v()],D.prototype,"subtypes",2),p([v()],D.prototype,"needle",2),p([v()],D.prototype,"users",2),D=p([C("erpl-relationships")],D);function Bs(t){let r=Se(t);return r?`${_t(r,new Date)} ${it(t)}`:t}function Vn(t,r){if(t==="ok"||t==="")return c;let e=t.charAt(0).toUpperCase()+t.slice(1);return a`<erpl-pill slot=${r??c} kind="warning">${e}</erpl-pill>`}var Jn=t=>t.finishedAt||t.startedAt,ye=class extends k{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[n,i]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:n,runs:i})}catch(n){e===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}renderStrip(e){let n=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${n.map(([i,s,o])=>a`<div class="stat">
          <div class="caps">${i.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${s}</div>
        </div>`)}
    </div>`}warningCount({warnings:e,warningCount:n}){return n?a`<span style="color:var(--warning-ink);font-weight:600">${n}
      ${n===1?"warning":"warnings"}</span>`:c}notes({warnings:e,warningCount:n,incompleteScopes:i}){let s=n-e.length;if(!(!e.length&&!i.length))return a`${e.map(o=>a`<div>${o.count>1?`${o.count} × `:""}${o.message}</div>`)}
    ${s>0?a`<div>${s} more not listed</div>`:c}
    ${i.length?a`<div>Not read completely: ${i.map(ve).join(" · ")}</div>`:c}`}renderRuns(e){let n=e.map(i=>({id:i.id,detail:this.notes(i),cells:[a`<span class="mono">${se(Jn(i))}</span>`,a`<span title=${i.scope}>${ve(i.scope)}</span>`,a`<span class="muted">${i.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${Br(i)}</span>${Vn(i.status)}${this.warningCount(i)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[3,3,2,4]}
        .rows=${n}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${Bs(Jn(e))} · ${ve(e.scope)}`:""}>
        ${e?Vn(e.status,"pill"):c}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:c}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:c}
    `}};ye.styles=[T,Q,_`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],ye.prototype,"transport",2),p([v()],ye.prototype,"data",2),p([v()],ye.prototype,"error",2),ye=p([C("erpl-sync-status")],ye);var re=class extends k{constructor(){super();this.route={name:"discover"};this.sidebar=new oe({name:"width.sidebar",initial:220,min:160,max:()=>Math.min(400,(this.clientWidth||window.innerWidth)-600)});new ge(this,[this.sidebar]),this.addEventListener(rr,e=>{e.stopPropagation();let{route:n}=e.detail;this.leaves(n)?this.ask({proceed:()=>this.go(n)}):this.router?.navigate(n)}),this.addEventListener(me,e=>this.name(e.detail.title))}unsaved(){return!!this.renderRoot?.querySelector("erpl-curate")?.dirty}leaves(e){return!(e.name==="curate"&&this.route.name==="curate"&&e.id===this.route.id)&&this.unsaved()}confirmLeave(){return this.unsaved()?new Promise(e=>this.ask({proceed:()=>e(!0),keep:()=>e(!1)})):Promise.resolve(!0)}ask(e){if(this.question?.keep?.(),!this.question){let n=document.activeElement;for(;n?.shadowRoot?.activeElement;)n=n.shadowRoot.activeElement;this.returnFocus=n}this.question=e}answer(e){let n=this.question;this.question=void 0,e?n?.proceed():n?.keep?.()}go(e){this.route=e,this.router?.navigate(e)}name(e){document.title=e?`${e} · erpl-adt catalog`:"erpl-adt catalog"}show(e){this.route=e,e.name==="sync"?this.name("Sync status"):e.name==="feed"?this.name("Export"):e.name==="discover"&&this.name(e.domain??"")}connectedCallback(){super.connectedCallback(),this.router=new $t,this.route=this.router.route,this.router.guard((e,n)=>this.leaves(e)?(this.ask({proceed:n}),!0):!1),this.router.subscribe(e=>this.show(e)),this.show(this.route)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}updated(){this.style.setProperty("--sidebar-width",`${this.sidebar.size}px`);let e=this.renderRoot.querySelector("dialog");e&&!e.open?(e.showModal(),e.querySelector(".keep").focus()):!e&&this.returnFocus&&(this.returnFocus.isConnected&&this.returnFocus.focus(),this.returnFocus=void 0)}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <erpl-splitter label="Resize navigation sidebar" .panel=${this.sidebar} .now=${this.sidebar.size}
        .limit=${this.sidebar.max}></erpl-splitter>
      <main class=${e?"flush":""}>${this.view(this.route)}</main>
      ${this.question?this.renderQuestion():c}`}renderQuestion(){return a`<dialog role="alertdialog" aria-labelledby="ask-title"
      @cancel=${e=>(e.preventDefault(),this.answer(!1))}>
      <strong id="ask-title">Discard unsaved changes?</strong>
      <p>Your edits to this entry are not saved.</p>
      <footer>
        <button type="button" class="keep" @click=${()=>this.answer(!1)}>Keep editing</button>
        <button type="button" @click=${()=>this.answer(!0)}>Discard changes</button>
      </footer>
    </dialog>`}view(e){switch(e.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${e.name==="entity"?e.id:""}
          domain=${e.name==="discover"&&e.domain||c}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${e.id} lens=${e.lens??"used-by"}
          view=${e.view??""}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${e.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export entity-id=${e.entity??""}></erpl-feed-export>`}}};re.styles=[T,_`
      :host {
        display: grid;
        grid-template-columns: var(--sidebar-width, 220px) 1px minmax(0, 1fr);
        grid-template-rows: minmax(0, 1fr);
        height: 100vh;
        overflow: hidden;
        background: var(--canvas-bg);
      }
      main { min-width: 0; overflow: auto; padding: var(--space-page-padding); }
      /* Discover draws its columns edge to edge and pads them itself. */
      main.flush { padding: 0; }
      dialog { max-width: 360px; padding: var(--space-lg); border: 1px solid var(--line-strong);
        border-radius: var(--radius-lg); background: var(--canvas-bg); color: var(--ink); }
      dialog::backdrop { background: rgb(0 0 0 / 0.4); }
      dialog p { margin: var(--space-xs) 0 var(--space-md); }
      dialog footer { display: flex; justify-content: flex-end; gap: var(--space-xs); }
      dialog button { padding: 6px 12px; border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); color: var(--ink); font: inherit; cursor: pointer; }
      /* A narrow window puts the sidebar above the view. */
      @media (max-width: 899px) {
        :host { grid-template-columns: minmax(0, 1fr); grid-template-rows: auto minmax(0, 1fr); }
        :host > erpl-splitter { display: none; }
      }
    `],p([Xt({context:E}),y({attribute:!1})],re.prototype,"transport",2),p([v()],re.prototype,"route",2),p([v()],re.prototype,"question",2),re=p([C("erpl-app-shell")],re);var Wn=t=>Object.entries(S(t)??{}).flatMap(([r,e])=>{let n=u(e);return n===null?[]:[[r,n]]});function zs(t){let r=u(t.low),e=u(t.high),n=[r,e].filter(Boolean).join(" – "),i=[u(t.op),n].filter(Boolean).join(" ");return{field:u(t.field)??u(t.name)??"",condition:i&&`${A(t.excluding)?"not ":""}${i}`,selected:A(t.selected)??!1,routine:u(t.routine)}}function Gn(t){let r=S(t.dtp_settings);return r?{type:u(r.dtp_type),sourceName:u(r.source_name),sourceType:u(r.source_type),sourceSystem:u(r.source_system),targetName:u(r.target_name),targetType:u(r.target_type),updateMode:u(r.request_selection_mode),semanticGroup:I(r.semantic_groups),filterRoutine:u(r.filter_routine),settings:[r.extraction,r.execution,r.runtime,r.error_handling,r.dtp_execution,r.settings].flatMap(Wn).map(([e,n])=>[lt(e),Mt(n)]),flow:$(S(r.definition)?.program_flow).map(e=>u(e.name)??u(e.id)??"").filter(Boolean),filters:$(t.dtp_filters).sort((e,n)=>(R(e.ordinal)??0)-(R(n.ordinal)??0)).map(zs)}:null}var Fs={true:"Yes",false:"No"},Us={real_time:"Real-time delta",gen_delta_field:"Generic delta field",gen_delta_type:"Generic delta type",decimal_character:"Decimal character"},qs=new Map([["D","Transaction data"],["TRAN","Transaction data"],["ATTR","Master data attributes"],["TEXT","Texts"],["HIER","Hierarchies"]]),Hs=new Map([["ASCIICONV","Text file"]]),Kn=(t,r)=>t&&r.has(t)?`${r.get(t)} (${t})`:t,Vs=t=>t.replace(/^#\/\/\/[^/]*\//,"");function Qn(t){let r=S(t.rsds_settings);if(!r)return null;let e=S(r.adapter),n=S(r.delta),i=$(e?.generic_property).map(s=>`${u(s.attribute)}=${u(s.value)??""}`);return{sourceSystem:u(r.source_system),type:Kn(u(r.rsds_type),qs),deltaProcess:u(r.delta_process),applicationComponent:u(r.application_component),adapter:e&&([Kn(u(e.name)??u(e.kind),Hs),...i].filter(Boolean).join(" · ")||null),delta:[n?.properties,n?.generic_delta,n?.conversion].flatMap(Wn).filter(([s,o])=>!(s==="delta"&&o===r.delta_process)).map(([s,o])=>[Us[s]??lt(s),Fs[o]??Vs(o)]),segments:$(r.segments).map(s=>({id:u(s.id)??"",description:u(s.description),psaVersion:u(S(s.technical_segment_info)?.psa_version),dateFrom:u(s.date_from_field),dateTo:u(s.date_to_field),language:u(s.language_field)})),fields:$(t.rsds_fields).map(s=>({name:u(s.name)??"",dataType:u(s.data_type),conversion:u(s.conversion_routine),transfer:A(s.transfer)}))}}var Yn=["rows","columns","free"],Xn={Equal:"=",NotEqual:"<>",GreaterThan:">",GreaterEqual:">=",LessThan:"<",LessEqual:"<=",TopN:"top",BottomN:"bottom",TopPercent:"top %",BottomPercent:"bottom %"},Ge=t=>u(S(t.description)?.value);function gr(t){return[...$(t.members),...$(t.child_members)].flatMap(r=>[r,...gr(r)])}function Js(t){let r=e=>{let n=u(S(t[`${e}_value`])?.value);if(n===null)return null;let i=u(t[`${e}_value_desc`]);return i&&i!==n?`${n} (${i})`:n};return[r("from"),r("to")].filter(Boolean).join(" – ")}function ei(t){let r=u(t.operator)??"Equal",e=Js(t),n=r==="Between"?"":Xn[r]??r;return`${A(t.exclude)?"not ":""}${[n,e].filter(Boolean).join(" ")}`}function Ks(t){return $(S(t.default_values)?.selections).flatMap(e=>$(e.tokens).map(ei))}function Ws(t,r){let e=u(S(t.first_member)?.member),n=R(t.alert_level);return[e&&r.get(e),ei(t),n===null?null:`(alert ${n})`].filter(Boolean).join(" ")}function Gs(t,r){return $(t.conditions).map((e,n)=>({name:Ge(e)??`Condition ${n+1}`,active:A(e.active)??!0,rules:$(e.tokens).map(i=>Ws(i,r))}))}var hr=["good","critical","bad"];function Zn(t,r,e){let[n,i]=[r,e].map(s=>s==="#"?null:s);return t==="Between"?n&&i?`${n} to ${i}`:n?`from ${n}`:`up to ${i??""}`:`${Xn[t??"Equal"]??t} ${n??""}`.trim()}function Qs(t){let r=/^([a-z]+)([1-3])$/i.exec(u(t)??""),e=r?hr.indexOf(r[1].toLowerCase()):-1;if(r&&e>=0)return{rank:e*3+Number(r[2]),severity:hr[e]};let n=R(t);return{rank:n,severity:n===null?null:hr[Math.floor((n-1)/3)]??null}}function Ys(t,r,e){return Array.isArray(t.exceptions)?$(t.exceptions).map((n,i)=>({name:u(n.description)??`Exception ${i+1}`,active:A(n.active)??!0,keyFigures:$(n.key_figures).map(s=>u(s.name)??u(s.key_figure)??u(s.id)??""),levels:$(n.levels).map(s=>({rank:R(s.rank),severity:u(s.severity),range:Zn(u(s.operator),u(s.low),u(s.high))}))})):$(r.exceptions).map((n,i)=>{let s=$(n.tokens),o=[S(n.defined_cell_first_struc),...s.map(l=>S(l.first_member))].map(l=>e.get(u(l?.member)??"")).filter(l=>!!l);return{name:Ge(n)??`Exception ${i+1}`,active:A(n.active)??!0,keyFigures:[...new Set(o)],levels:s.map(l=>({...Qs(l.alert_level),range:Zn(u(l.operator),u(S(l.from_value)?.value),u(S(l.to_value)?.value))}))}})}function ti(t){if(!Array.isArray(t.query_components))return null;let r=$(t.query_components).sort((h,w)=>(R(h.ordinal)??0)-(R(w.ordinal)??0)),e=S(r.find(h=>h.role==="component")?.definition)??{},n=S(e.main_component)??{},i=$(e.sub_components),s=h=>u(h.component_type)??"",o=new Map,l=new Map;for(let h of Yn)for(let w of $(n[h])){let x=u(w.info_object_name);x&&o.set(`${h}/${x}`,w);for(let P of gr(w)){let G=u(P.id),le=Ge(P);G&&le&&l.set(G,le)}}let d=Yn.flatMap(h=>r.filter(w=>w.role===h).map(w=>{let x=u(w.name)??"",P=o.get(`${h}/${x}`),G=P?.kind==="CustomDimension",le=P&&G?gr(P).map(Ge).filter(Boolean).join(", "):"",vr=P?Ge(P):null;return{axis:h,name:x,structure:G,title:le?[vr,le].filter(Boolean).join(": "):vr}})),m=r.filter(h=>h.role==="filter"&&u(h.formula)!==null).map(h=>({name:u(h.name)??"",condition:u(h.formula),kind:S(h.attributes)?.usageType==="asFilter"?"Fixed":"Default"})),b=r.filter(h=>s(h)==="VARIABLE").map(h=>{let w=u(h.name)??"",x=i.find(P=>P.technical_name===w)??{};return{name:w,description:Ge(x),infoObject:u(x.info_object)??u(S(h.attributes)?.infoObject),type:u(x.type),represents:u(x.represents),inputType:u(x.input_type),processing:u(x.proc_type),defaults:Ks(x)}}),g=r.filter(h=>s(h)==="RESTRICTEDMEASURE"||s(h)==="CALCULATEDMEASURE"||(h.role==="member"||h.role==="definition")&&(s(h)==="selection"||s(h)==="formula")).map(h=>{let w=u(h.formula),x=s(h)==="RESTRICTEDMEASURE"||s(h)==="selection"&&(Array.isArray(h.restrictions)||!!w?.includes(" WHERE ")),P=u(h.exception_aggregation),G=u(h.exception_ref_iobj);return{name:u(h.name)??"",kind:x?"restricted":s(h)==="selection"?"basic":"calculated",definition:w,exception:P&&[P,G].filter(Boolean).join(" by ")}});return{infoProvider:u(e.info_provider),characteristics:d,filters:m,variables:b,keyFigures:g,conditions:Gs(n,l),exceptions:Ys(e,n,l)}}function Zs(t){return{periods:R(t.periods),calculationType:u(t.calculation_type),stockKeyfigure:u(t.stock_keyfigure),demandKeyfigure:u(t.demand_keyfigure),timeGranularity:u(t.time_granularity)}}function Xs(t){let r=S(t.infoobject);if(!r)return null;let e=S(r.stock_coverage),n=u(r.iobj_type),i=u(r.inventory_type);return{iobjType:n,aggregation:u(r.aggregation),exceptionAggregation:u(r.exception_aggregation),exceptionRefIobj:u(r.exception_ref_iobj),unitIobj:u(r.unit_iobj),fixedUnit:u(r.fixed_unit),fixedCurrency:u(r.fixed_currency),decimals:R(r.decimals),inventoryType:i,inflowIobj:u(r.inflow_iobj),outflowIobj:u(r.outflow_iobj),valueChangeIobj:u(r.value_change_iobj),stockCoverage:e&&Zs(e),hasMasterData:A(r.has_master_data),hasTexts:A(r.has_texts),textsLanguageDependent:A(r.texts_language_dependent),textsTimeDependent:A(r.texts_time_dependent),hasHierarchies:A(r.has_hierarchies),hierarchyTimeDependency:u(S(r.hierarchy_props)?.time_dependency),compounding:I($(t.iobj_compounding).map(s=>s.compound_iobj)),attributes:$(t.iobj_attributes).map(s=>({name:u(s.attribute_iobj)??"",type:u(s.attr_type),timeDependent:A(s.time_dependent),navName:u(s.nav_name)})),isKeyFigure:n==="KYF",isNonCumulative:i==="1"||i==="2"}}var ri={activate_data:["Activate data","activateData"],write_changelog:["Write change log","writeChangelog"],unique_records:["Unique data records","uniqueDataRecords"],direct_update:["Direct update","directUpdate"],planning_mode:["Planning mode","planningMode"],is_ncum:["Non-cumulative key figures","isNcum"],snapshot:["Snapshot scenario","snapShotScenario"],cube_delta_only:["Cube delta only","cubeDeltaOnly"]};function eo(t){let r=S(t.adso_settings);if(!r)return null;let e=new Set(["ncumtim",...Object.values(ri).map(([,s])=>s)]),n=[];for(let[s,[o]]of Object.entries(ri)){let l=A(r[s]);l!==null&&n.push({label:o,value:l?"Yes":"No"})}let i=u(r.ncum_time);i!==null&&n.push({label:"Non-cumulative time characteristic",value:i});for(let[s,o]of Object.entries(S(r.settings)??{})){let l=u(o);!e.has(s)&&l!==null&&n.push({label:lt(s),value:Mt(l)})}return{modelType:u(r.model_type),rows:n}}function to(t){let r={};for(let[e,n]of Object.entries(t)){let i=u(n);i!==null&&(r[e]=i)}return r.join_type===r.joinType&&delete r.join_type,{leftFields:I(t.left_fields),rightFields:I(t.right_fields),properties:r}}function ro(t){return["hcpr_settings","hcpr_nodes","hcpr_inputs","hcpr_mappings"].some(e=>e in t)?{nodes:$(t.hcpr_nodes).map(e=>({name:u(e.node)??"",type:u(e.node_type),isDefault:A(e.is_default)??!1,joins:$(e.joins).map(to)})),inputs:$(t.hcpr_inputs).map(e=>({node:u(e.node)??"",input:u(e.input)??"",alias:u(e.alias),provider:u(e.provider),providerType:u(e.provider_type)})),mappings:$(t.hcpr_mappings).map(e=>({node:u(e.node)??"",input:u(e.input)??"",target:u(e.target_field)??"",source:u(e.source_field),constant:typeof e.constant=="string"?e.constant:null,isNull:A(e.is_null)??!1}))}:null}function no(t){if(!["trfn_settings","trfn_rules","trfn_routines"].some(n=>n in t))return null;let e=S(t.trfn_settings);return{sourceName:u(e?.source_name),sourceType:u(e?.source_type),targetName:u(e?.target_name),targetType:u(e?.target_type),rules:$(t.trfn_rules).map(n=>({ruleId:u(n.rule_id),groupId:u(n.group_id),ruleType:u(n.rule_type),kind:u(n.kind),sourceFields:I(n.source_fields),targetFields:I(n.target_fields),formula:u(n.formula),constant:u(n.constant),lookupObject:u(n.lookup_object),lookupType:u(n.lookup_type),routineClass:u(n.routine_class),routineMethod:u(n.routine_method)})),routines:$(t.trfn_routines).map(n=>({kind:u(n.kind),className:u(n.class_name),method:u(n.method),field:u(n.field),source:u(n.abap_source)}))}}function io(t){let r=S(Array.isArray(t)?t[0]:t);return r?u(r.reason)??"the system does not serve it":null}function ni(t){if(!j(t))return null;let r=I(t.unknown_parts);return{raw:t,infoObject:Xs(t),adso:eo(t),hcpr:ro(t),trfn:no(t),query:ti(t),dtp:Gn(t),rsds:Qn(t),providerFields:$(t.provider_fields).map(e=>({name:u(e.name)??"",infoObject:u(e.info_object),dimension:u(e.dimension),role:u(e.role),aggregation:u(e.aggregation)})),detailsUnavailable:io(t.details_unavailable),schemaComplete:A(t.schema_complete)??!0,unknownParts:r,unknownPartsTotal:R(t.unknown_parts_total)??r.length}}function so(t){let r=S(t?.exception_aggregation),e=u(r?.type);if(!r||e===null)return null;let n=I(r.ref_characteristics),i=n.length?n.join(", "):u(r.ref_characteristic);return i===null?e:`${e} by ${i}`}function oo(t){let r=S(t.annotations);return{name:f(t.name)??"",dataType:f(t.data_type),role:f(t.role),description:f(t.description),length:R(t.length),decimals:R(t.decimals),aggregation:f(t.aggregation),unit:f(t.unit),formula:f(t.formula),isKey:A(t.is_key)??!1,checkTable:f(t.check_table),fixedValues:Array.isArray(t.fixed_values)?t.fixed_values:null,sourceExpression:f(t.source_expression),annotations:Array.isArray(t.annotations)?t.annotations:null,notes:r,exceptionAggregation:so(r),nonCumulative:r?.non_cumulative===!0}}function Bt(t){let r=f(t.biz_curated_by),e=f(t.biz_curated_at);return{id:f(t.id)??"",domain:f(t.domain)??"",objectType:f(t.object_type)??"",objectSubtype:f(t.object_subtype),technicalName:f(t.technical_name)??"",displayName:f(t.display_name)??"",packageOrInfoarea:f(t.package_or_infoarea),bizDefinition:f(t.biz_definition),bizOwner:f(t.biz_owner),bizLob:f(t.biz_lob),bizConfidentiality:f(t.biz_confidentiality),bizCuratedBy:r,bizCuratedAt:e,extractedAt:f(t.extracted_at),changedAt:f(t.changed_at),sourceTable:f(t.source_table),fields:$(t.fields).map(oo),bw:ni(t.bw),isCurated:r!==null||e!==null}}function ao(t){let r=Bt(t);return{...r,isCurated:r.isCurated||t.curated===!0}}function ii(t){return{hits:$(t.hits).map(r=>({entity:ao(r),score:typeof r.score=="number"?r.score:0,similar:typeof r.curated=="boolean"&&typeof r.score=="number"&&r.score<=100})),hasMore:A(t.has_more)??!1,nextCursor:R(t.next_cursor)}}function si(t){return{id:f(t.id)??"",fromId:f(t.from_id)??"",toId:f(t.to_id)??"",kind:f(t.kind)??"",kinds:I(t.kinds).length?I(t.kinds):[f(t.kind)??""],fromSubtype:f(t.from_subtype)??f(t.from_object_subtype),toSubtype:f(t.to_subtype)??f(t.to_object_subtype),resolution:f(t.resolution)??"",detail:S(t.detail),depth:R(t.depth),fromTechnicalName:f(t.from_technical_name),fromObjectType:f(t.from_object_type),fromDisplayName:f(t.from_display_name),toTechnicalName:f(t.to_technical_name),toObjectType:f(t.to_object_type),toDisplayName:f(t.to_display_name)}}function fr(t){return{edges:$(t.edges).map(si),hasMore:A(t.has_more)??!1,nextCursor:R(t.next_cursor)}}function br(t){return{chain:$(t.chain).map(si),truncated:A(t.truncated)??!1,truncatedBy:f(t.truncated_by)}}function oi(t){return $(t.fields).map(r=>({name:f(r.name)??"",formula:f(r.formula)??""}))}function lo(t){return{id:f(t.id)??"",startedAt:f(t.started_at)??"",finishedAt:f(t.finished_at)??"",mode:f(t.mode)??"",scope:f(t.scope)??"",added:R(t.added)??0,changed:R(t.changed)??0,removed:R(t.removed)??0,unchanged:R(t.unchanged)??0,status:f(t.status)??"",warnings:(Array.isArray(t.warnings)?t.warnings:[]).flatMap(co),warningCount:R(t.warning_count)??(Array.isArray(t.warnings)?t.warnings.length:0),incompleteScopes:I(t.incomplete_scopes)}}function co(t){if(typeof t=="string")return[{message:t,count:1}];let r=S(t),e=f(r?.message);return e===null?[]:[{message:e,count:R(r?.count)??1}]}function ai(t){return $(t.runs).map(lo)}function li(t){let r=S(t.cache_last_run);return{entityCount:R(t.entity_count)??0,fieldCount:R(t.field_count)??0,edgeCount:R(t.edge_count)??0,unresolvedEdgeCount:R(t.unresolved_edge_count)??0,curatedEntityCount:R(t.curated_entity_count)??0,schemaVersion:R(t.schema_version)??0,systemSid:f(t.system_sid),systemSids:Array.isArray(t.system_sids)?t.system_sids.map(String):[],cacheSyncedAt:f(t.cache_synced_at),cacheSyncedScope:f(t.cache_synced_scope),cacheLastRun:r&&{finishedAt:f(r.finished_at)??"",scope:f(r.scope)??"",status:f(r.status)??""}}}function di(t){return{domain:f(t.domain)??"",objectType:f(t.object_type)??"",count:R(t.count)??0}}function ci(t){return $(t.types).map(di)}function pi(t){return $(t.subtypes).map(r=>({...di(r),objectSubtype:f(r.object_subtype)??""}))}function ui(t){return{svg:f(t.svg),renderer:f(t.renderer)??"none",reason:f(t.reason),nodes:$(t.nodes).map(r=>({id:f(r.id)??"",technicalName:f(r.technical_name)??"",objectType:f(r.object_type)??"",subtype:f(r.subtype)??"",displayName:f(r.display_name)??"",depth:R(r.depth)??0})),edges:$(t.edges).map(r=>({fromId:f(r.from_id)??"",toId:f(r.to_id)??"",kind:f(r.kind)??""})),truncated:A(t.truncated)??!1,omitted:{upstream:R(S(t.omitted)?.upstream)??0,downstream:R(S(t.omitted)?.downstream)??0}}}var z=class extends Error{constructor(e,n,i){super(n);this.kind=e;this.name="CatalogError";this.code=i}};function mi(t){let{code:r,message:e}=t??{};return new z("rpc",typeof e=="string"?e:"Unknown MCP error",typeof r=="number"?r:void 0)}function hi(t){if(t instanceof z)return t;let r=t instanceof Error?t.message:String(t);return new z("transport",r)}var po=t=>Object.fromEntries(Object.entries(t).filter(([,r])=>r!==void 0));function uo(t){let r=Array.isArray(t.content)?t.content[0]:void 0,e=j(r)&&typeof r.text=="string"?r.text:"The tool failed";try{let n=JSON.parse(e),i=j(n)&&j(n.error)?n.error:n;if(j(i)&&typeof i.message=="string")return new z("tool",i.message)}catch{}return new z("tool",e)}function mo(t){if(!j(t))throw new z("protocol","Empty response from the MCP server");if(t.isError===!0)throw uo(t);if(j(t.structuredContent))return t.structuredContent;let r=Array.isArray(t.content)?t.content[0]:void 0;if(j(r)&&typeof r.text=="string"){try{let e=JSON.parse(r.text);if(j(e))return e}catch{}throw new z("protocol","The tool returned no JSON object")}throw new z("protocol","The tool returned no content")}var zt=class{constructor(){this.revision=0;this.invalidated=new Set}onInvalidate(r){return this.invalidated.add(r),()=>this.invalidated.delete(r)}invalidate(){this.revision+=1;for(let r of[...this.invalidated])r()}async toolArguments(r){let e=await this.rpc?.("tools/list",{}),n=$(j(e)?e.tools:void 0).find(i=>i.name===r);return Object.keys(S(S(n?.inputSchema)?.properties)??{})}async callTool(r,e={}){return mo(await this.toolsCall(r,po(e)))}async search(r,e={}){return ii(await this.callTool("catalog_search",{query:r,mode:e.mode,max_results:e.maxResults,cursor:e.cursor,domain:e.domain,object_type:e.objectType,subtype:e.objectSubtype,curated_only:e.curatedOnly}))}async getEntity(r){try{return Bt(await this.callTool("catalog_get",{id:r,sections:["all"]}))}catch(e){if(e instanceof z&&e.message.startsWith("No entity with id"))return null;throw e}}async edgesTo(r,e={}){let n={id:r,direction:"in",max_results:e.maxResults,cursor:e.cursor};return fr(await this.callTool("catalog_edges",n))}async edgesFrom(r,e={}){return fr(await this.callTool("catalog_edges",{id:r,kinds:e.kinds?.length?e.kinds:void 0,max_results:e.maxResults,cursor:e.cursor}))}async lineage(r,e={}){let n={id:r,max_depth:e.maxDepth,direction:e.direction},i=await this.callTool("catalog_lineage",n),s=br(i);for(;i.has_more===!0;)i=await this.callTool("catalog_lineage",{...n,cursor:i.next_cursor}),s.chain.push(...br(i).chain);return s}async lineageDiagram(r,e={}){let{direction:n,maxDepth:i,variant:s}=e,o={id:r,direction:n,max_depth:i,variant:s,include_svg:!0};return ui(await this.callTool("catalog_lineage_diagram",o))}async driverTree(r){return oi(await this.callTool("catalog_driver_tree",{id:r}))}async syncStatus(r={}){let e={max_results:r.maxResults};return ai(await this.callTool("catalog_sync_status",e))}async stats(){let r=li(await this.callTool("catalog_stats")),e=this.syncedAt!==void 0&&r.cacheSyncedAt!==this.syncedAt;return this.syncedAt=r.cacheSyncedAt,e&&this.invalidate(),r}async objectTypes(r){let e={query:r||void 0};return ci(await this.callTool("catalog_object_types",e))}async objectSubtypes(r){let e={query:r||void 0};return pi(await this.callTool("catalog_object_subtypes",e))}async annotate(r,e){let{definition:n,owner:i,lob:s,confidentiality:o}=e;await this.callTool("catalog_annotate",{id:r,definition:n,owner:i,lob:s,confidentiality:o}),this.invalidate()}};var gi="erpl-adt.token",Ft=class{constructor(r=window){this.page=r;this.memory="";this.takeFromAddress()}get(){this.takeFromAddress();try{return this.page.sessionStorage.getItem(gi)??this.memory}catch{return this.memory}}ask(r){let e=this.get();return e&&e!==r?Promise.resolve(e):(this.asking??=this.prompt(r!=="").finally(()=>{this.asking=void 0}),this.asking)}keep(r){this.memory=r;try{this.page.sessionStorage.setItem(gi,r)}catch{}}takeFromAddress(){let{pathname:r,search:e,hash:n}=this.page.location,i=n.replace(/^#/,"").split("&"),s=i.find(d=>d.startsWith("token="));if(s===void 0)return;let o=i.filter(d=>!d.startsWith("token=")).join("&");this.page.history.replaceState(this.page.history.state,"",`${r}${e}${o?`#${o}`:""}`);let l=s.slice(6);try{l=decodeURIComponent(l)}catch{}l&&this.keep(l)}prompt(r){let e=this.page.document,n=e.createElement("dialog");n.setAttribute("data-erpl-token",""),n.setAttribute("aria-label","Access token");let i=e.createElement("form"),s=e.createElement("p");s.textContent=r?"That access token was not accepted. Enter the one the server was started with.":"This catalog needs an access token. Enter the one the server was started with.";let o=e.createElement("input");o.type="password",o.required=!0,o.autocomplete="off",o.setAttribute("aria-label","Access token");let l=e.createElement("button");return l.type="submit",l.textContent="Open catalog",i.append(s,o,l),n.append(i),e.body.append(n),new Promise(d=>{let m=!1,b=g=>{m||(m=!0,n.remove(),g&&this.keep(g),d(g))};i.addEventListener("submit",g=>{g.preventDefault();let h=o.value.trim();h&&b(h)}),n.addEventListener("cancel",()=>b(null)),n.addEventListener("close",()=>b(null)),typeof n.showModal=="function"?n.showModal():n.setAttribute("open",""),o.focus()})}};var ho=3e5,go=9e4,Ut=class extends zt{constructor(e={}){super();this.nextId=1;this.url=`${(e.baseUrl??"").replace(/\/+$/,"")}/mcp`,this.fetch=e.fetch??((n,i)=>fetch(n,i)),this.timeoutMs=e.timeoutMs??3e4,this.tokens=e.tokens??(!e.baseUrl&&!e.fetch&&typeof window<"u"?new Ft:void 0)}async post(e,n,i,s){try{let o=await this.fetch(this.url,{method:"POST",headers:{"Content-Type":"application/json",...s?{Authorization:`Bearer ${s}`}:{}},body:JSON.stringify({jsonrpc:"2.0",id:this.nextId++,method:e,params:n}),signal:AbortSignal.timeout(i)});return{response:o,body:await o.text()}}catch(o){throw hi(o)}}toolsCall(e,n){let i=e==="catalog_export"?ho:e==="adt_data_preview"?go:0,s=Math.max(this.timeoutMs,i);return this.send("tools/call",{name:e,arguments:n},s)}rpc(e,n){return this.send(e,n,this.timeoutMs)}async send(e,n,i){let s=this.tokens?.get()??"",{response:o,body:l}=await this.post(e,n,i,s);for(;o.status===401&&this.tokens;){let m=await this.tokens.ask(s);if(m===null)break;s=m,{response:o,body:l}=await this.post(e,n,i,s)}if(o.status===401&&this.tokens)throw new z("transport","The catalog server needs an access token");let d;try{d=JSON.parse(l)}catch{}if(d?.error)throw mi(d.error);if(!o.ok)throw new z("transport",`The catalog server answered HTTP ${o.status}`);if(!d)throw new z("protocol","The catalog server did not answer with JSON");return d.result}};var fi=document.querySelector("erpl-app-shell");fi instanceof re&&(fi.transport=new Ut);
