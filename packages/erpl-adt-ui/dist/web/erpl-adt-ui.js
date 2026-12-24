var li=Object.defineProperty;var ci=Object.getOwnPropertyDescriptor;var p=(t,n,e,r)=>{for(var i=r>1?void 0:r?ci(n,e):n,s=t.length-1,o;s>=0;s--)(o=t[s])&&(i=(r?o(n,e,i):o(i))||i);return r&&i&&li(n,e,i),i};var st=globalThis,ot=st.ShadowRoot&&(st.ShadyCSS===void 0||st.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,Lt=Symbol(),un=new WeakMap,He=class{constructor(n,e,r){if(this._$cssResult$=!0,r!==Lt)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=n,this.t=e}get styleSheet(){let n=this.o,e=this.t;if(ot&&n===void 0){let r=e!==void 0&&e.length===1;r&&(n=un.get(e)),n===void 0&&((this.o=n=new CSSStyleSheet).replaceSync(this.cssText),r&&un.set(e,n))}return n}toString(){return this.cssText}},mn=t=>new He(typeof t=="string"?t:t+"",void 0,Lt),k=(t,...n)=>{let e=t.length===1?t[0]:n.reduce((r,i,s)=>r+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(i)+t[s+1],t[0]);return new He(e,t,Lt)},hn=(t,n)=>{if(ot)t.adoptedStyleSheets=n.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of n){let r=document.createElement("style"),i=st.litNonce;i!==void 0&&r.setAttribute("nonce",i),r.textContent=e.cssText,t.appendChild(r)}},jt=ot?t=>t:t=>t instanceof CSSStyleSheet?(n=>{let e="";for(let r of n.cssRules)e+=r.cssText;return mn(e)})(t):t;var{is:di,defineProperty:pi,getOwnPropertyDescriptor:ui,getOwnPropertyNames:mi,getOwnPropertySymbols:hi,getPrototypeOf:gi}=Object,at=globalThis,gn=at.trustedTypes,fi=gn?gn.emptyScript:"",vi=at.reactiveElementPolyfillSupport,Je=(t,n)=>t,Ke={toAttribute(t,n){switch(n){case Boolean:t=t?fi:null;break;case Object:case Array:t=t==null?t:JSON.stringify(t)}return t},fromAttribute(t,n){let e=t;switch(n){case Boolean:e=t!==null;break;case Number:e=t===null?null:Number(t);break;case Object:case Array:try{e=JSON.parse(t)}catch{e=null}}return e}},lt=(t,n)=>!di(t,n),fn={attribute:!0,type:String,converter:Ke,reflect:!1,useDefault:!1,hasChanged:lt};Symbol.metadata??=Symbol("metadata"),at.litPropertyMetadata??=new WeakMap;var ee=class extends HTMLElement{static addInitializer(n){this._$Ei(),(this.l??=[]).push(n)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(n,e=fn){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(n)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(n,e),!e.noAccessor){let r=Symbol(),i=this.getPropertyDescriptor(n,r,e);i!==void 0&&pi(this.prototype,n,i)}}static getPropertyDescriptor(n,e,r){let{get:i,set:s}=ui(this.prototype,n)??{get(){return this[e]},set(o){this[e]=o}};return{get:i,set(o){let l=i?.call(this);s?.call(this,o),this.requestUpdate(n,l,r)},configurable:!0,enumerable:!0}}static getPropertyOptions(n){return this.elementProperties.get(n)??fn}static _$Ei(){if(this.hasOwnProperty(Je("elementProperties")))return;let n=gi(this);n.finalize(),n.l!==void 0&&(this.l=[...n.l]),this.elementProperties=new Map(n.elementProperties)}static finalize(){if(this.hasOwnProperty(Je("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(Je("properties"))){let e=this.properties,r=[...mi(e),...hi(e)];for(let i of r)this.createProperty(i,e[i])}let n=this[Symbol.metadata];if(n!==null){let e=litPropertyMetadata.get(n);if(e!==void 0)for(let[r,i]of e)this.elementProperties.set(r,i)}this._$Eh=new Map;for(let[e,r]of this.elementProperties){let i=this._$Eu(e,r);i!==void 0&&this._$Eh.set(i,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(n){let e=[];if(Array.isArray(n)){let r=new Set(n.flat(1/0).reverse());for(let i of r)e.unshift(jt(i))}else n!==void 0&&e.push(jt(n));return e}static _$Eu(n,e){let r=e.attribute;return r===!1?void 0:typeof r=="string"?r:typeof n=="string"?n.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(n=>this.enableUpdating=n),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(n=>n(this))}addController(n){(this._$EO??=new Set).add(n),this.renderRoot!==void 0&&this.isConnected&&n.hostConnected?.()}removeController(n){this._$EO?.delete(n)}_$E_(){let n=new Map,e=this.constructor.elementProperties;for(let r of e.keys())this.hasOwnProperty(r)&&(n.set(r,this[r]),delete this[r]);n.size>0&&(this._$Ep=n)}createRenderRoot(){let n=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return hn(n,this.constructor.elementStyles),n}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(n=>n.hostConnected?.())}enableUpdating(n){}disconnectedCallback(){this._$EO?.forEach(n=>n.hostDisconnected?.())}attributeChangedCallback(n,e,r){this._$AK(n,r)}_$ET(n,e){let r=this.constructor.elementProperties.get(n),i=this.constructor._$Eu(n,r);if(i!==void 0&&r.reflect===!0){let s=(r.converter?.toAttribute!==void 0?r.converter:Ke).toAttribute(e,r.type);this._$Em=n,s==null?this.removeAttribute(i):this.setAttribute(i,s),this._$Em=null}}_$AK(n,e){let r=this.constructor,i=r._$Eh.get(n);if(i!==void 0&&this._$Em!==i){let s=r.getPropertyOptions(i),o=typeof s.converter=="function"?{fromAttribute:s.converter}:s.converter?.fromAttribute!==void 0?s.converter:Ke;this._$Em=i;let l=o.fromAttribute(e,s.type);this[i]=l??this._$Ej?.get(i)??l,this._$Em=null}}requestUpdate(n,e,r,i=!1,s){if(n!==void 0){let o=this.constructor;if(i===!1&&(s=this[n]),r??=o.getPropertyOptions(n),!((r.hasChanged??lt)(s,e)||r.useDefault&&r.reflect&&s===this._$Ej?.get(n)&&!this.hasAttribute(o._$Eu(n,r))))return;this.C(n,e,r)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(n,e,{useDefault:r,reflect:i,wrapped:s},o){r&&!(this._$Ej??=new Map).has(n)&&(this._$Ej.set(n,o??e??this[n]),s!==!0||o!==void 0)||(this._$AL.has(n)||(this.hasUpdated||r||(e=void 0),this._$AL.set(n,e)),i===!0&&this._$Em!==n&&(this._$Eq??=new Set).add(n))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let n=this.scheduleUpdate();return n!=null&&await n,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[i,s]of this._$Ep)this[i]=s;this._$Ep=void 0}let r=this.constructor.elementProperties;if(r.size>0)for(let[i,s]of r){let{wrapped:o}=s,l=this[i];o!==!0||this._$AL.has(i)||l===void 0||this.C(i,void 0,s,l)}}let n=!1,e=this._$AL;try{n=this.shouldUpdate(e),n?(this.willUpdate(e),this._$EO?.forEach(r=>r.hostUpdate?.()),this.update(e)):this._$EM()}catch(r){throw n=!1,this._$EM(),r}n&&this._$AE(e)}willUpdate(n){}_$AE(n){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(n)),this.updated(n)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(n){return!0}update(n){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(n){}firstUpdated(n){}};ee.elementStyles=[],ee.shadowRootOptions={mode:"open"},ee[Je("elementProperties")]=new Map,ee[Je("finalized")]=new Map,vi?.({ReactiveElement:ee}),(at.reactiveElementVersions??=[]).push("2.1.2");var Bt=globalThis,vn=t=>t,ct=Bt.trustedTypes,bn=ct?ct.createPolicy("lit-html",{createHTML:t=>t}):void 0,zt="$lit$",te=`lit$${Math.random().toFixed(9).slice(2)}$`,Ut="?"+te,bi=`<${Ut}>`,ye=document,Qe=()=>ye.createComment(""),Ge=t=>t===null||typeof t!="object"&&typeof t!="function",Ft=Array.isArray,Cn=t=>Ft(t)||typeof t?.[Symbol.iterator]=="function",It=`[ 	
\f\r]`,We=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,yn=/-->/g,xn=/>/g,ve=RegExp(`>|${It}(?:([^\\s"'>=/]+)(${It}*=${It}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),wn=/'/g,$n=/"/g,_n=/^(?:script|style|textarea|title)$/i,qt=t=>(n,...e)=>({_$litType$:t,strings:n,values:e}),a=qt(1),Ze=qt(2),Xs=qt(3),q=Symbol.for("lit-noChange"),d=Symbol.for("lit-nothing"),kn=new WeakMap,be=ye.createTreeWalker(ye,129);function Tn(t,n){if(!Ft(t)||!t.hasOwnProperty("raw"))throw Error("invalid template strings array");return bn!==void 0?bn.createHTML(n):n}var Sn=(t,n)=>{let e=t.length-1,r=[],i,s=n===2?"<svg>":n===3?"<math>":"",o=We;for(let l=0;l<e;l++){let c=t[l],m,y,f=-1,h=0;for(;h<c.length&&(o.lastIndex=h,y=o.exec(c),y!==null);)h=o.lastIndex,o===We?y[1]==="!--"?o=yn:y[1]!==void 0?o=xn:y[2]!==void 0?(_n.test(y[2])&&(i=RegExp("</"+y[2],"g")),o=ve):y[3]!==void 0&&(o=ve):o===ve?y[0]===">"?(o=i??We,f=-1):y[1]===void 0?f=-2:(f=o.lastIndex-y[2].length,m=y[1],o=y[3]===void 0?ve:y[3]==='"'?$n:wn):o===$n||o===wn?o=ve:o===yn||o===xn?o=We:(o=ve,i=void 0);let x=o===ve&&t[l+1].startsWith("/>")?" ":"";s+=o===We?c+bi:f>=0?(r.push(m),c.slice(0,f)+zt+c.slice(f)+te+x):c+te+(f===-2?l:x)}return[Tn(t,s+(t[e]||"<?>")+(n===2?"</svg>":n===3?"</math>":"")),r]},Ye=class t{constructor({strings:n,_$litType$:e},r){let i;this.parts=[];let s=0,o=0,l=n.length-1,c=this.parts,[m,y]=Sn(n,e);if(this.el=t.createElement(m,r),be.currentNode=this.el.content,e===2||e===3){let f=this.el.content.firstChild;f.replaceWith(...f.childNodes)}for(;(i=be.nextNode())!==null&&c.length<l;){if(i.nodeType===1){if(i.hasAttributes())for(let f of i.getAttributeNames())if(f.endsWith(zt)){let h=y[o++],x=i.getAttribute(f).split(te),C=/([.?@])?(.*)/.exec(h);c.push({type:1,index:s,name:C[2],strings:x,ctor:C[1]==="."?pt:C[1]==="?"?ut:C[1]==="@"?mt:we}),i.removeAttribute(f)}else f.startsWith(te)&&(c.push({type:6,index:s}),i.removeAttribute(f));if(_n.test(i.tagName)){let f=i.textContent.split(te),h=f.length-1;if(h>0){i.textContent=ct?ct.emptyScript:"";for(let x=0;x<h;x++)i.append(f[x],Qe()),be.nextNode(),c.push({type:2,index:++s});i.append(f[h],Qe())}}}else if(i.nodeType===8)if(i.data===Ut)c.push({type:2,index:s});else{let f=-1;for(;(f=i.data.indexOf(te,f+1))!==-1;)c.push({type:7,index:s}),f+=te.length-1}s++}}static createElement(n,e){let r=ye.createElement("template");return r.innerHTML=n,r}};function xe(t,n,e=t,r){if(n===q)return n;let i=r!==void 0?e._$Co?.[r]:e._$Cl,s=Ge(n)?void 0:n._$litDirective$;return i?.constructor!==s&&(i?._$AO?.(!1),s===void 0?i=void 0:(i=new s(t),i._$AT(t,e,r)),r!==void 0?(e._$Co??=[])[r]=i:e._$Cl=i),i!==void 0&&(n=xe(t,i._$AS(t,n.values),i,r)),n}var dt=class{constructor(n,e){this._$AV=[],this._$AN=void 0,this._$AD=n,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(n){let{el:{content:e},parts:r}=this._$AD,i=(n?.creationScope??ye).importNode(e,!0);be.currentNode=i;let s=be.nextNode(),o=0,l=0,c=r[0];for(;c!==void 0;){if(o===c.index){let m;c.type===2?m=new Oe(s,s.nextSibling,this,n):c.type===1?m=new c.ctor(s,c.name,c.strings,this,n):c.type===6&&(m=new ht(s,this,n)),this._$AV.push(m),c=r[++l]}o!==c?.index&&(s=be.nextNode(),o++)}return be.currentNode=ye,i}p(n){let e=0;for(let r of this._$AV)r!==void 0&&(r.strings!==void 0?(r._$AI(n,r,e),e+=r.strings.length-2):r._$AI(n[e])),e++}},Oe=class t{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(n,e,r,i){this.type=2,this._$AH=d,this._$AN=void 0,this._$AA=n,this._$AB=e,this._$AM=r,this.options=i,this._$Cv=i?.isConnected??!0}get parentNode(){let n=this._$AA.parentNode,e=this._$AM;return e!==void 0&&n?.nodeType===11&&(n=e.parentNode),n}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(n,e=this){n=xe(this,n,e),Ge(n)?n===d||n==null||n===""?(this._$AH!==d&&this._$AR(),this._$AH=d):n!==this._$AH&&n!==q&&this._(n):n._$litType$!==void 0?this.$(n):n.nodeType!==void 0?this.T(n):Cn(n)?this.k(n):this._(n)}O(n){return this._$AA.parentNode.insertBefore(n,this._$AB)}T(n){this._$AH!==n&&(this._$AR(),this._$AH=this.O(n))}_(n){this._$AH!==d&&Ge(this._$AH)?this._$AA.nextSibling.data=n:this.T(ye.createTextNode(n)),this._$AH=n}$(n){let{values:e,_$litType$:r}=n,i=typeof r=="number"?this._$AC(n):(r.el===void 0&&(r.el=Ye.createElement(Tn(r.h,r.h[0]),this.options)),r);if(this._$AH?._$AD===i)this._$AH.p(e);else{let s=new dt(i,this),o=s.u(this.options);s.p(e),this.T(o),this._$AH=s}}_$AC(n){let e=kn.get(n.strings);return e===void 0&&kn.set(n.strings,e=new Ye(n)),e}k(n){Ft(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,r,i=0;for(let s of n)i===e.length?e.push(r=new t(this.O(Qe()),this.O(Qe()),this,this.options)):r=e[i],r._$AI(s),i++;i<e.length&&(this._$AR(r&&r._$AB.nextSibling,i),e.length=i)}_$AR(n=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);n!==this._$AB;){let r=vn(n).nextSibling;vn(n).remove(),n=r}}setConnected(n){this._$AM===void 0&&(this._$Cv=n,this._$AP?.(n))}},we=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(n,e,r,i,s){this.type=1,this._$AH=d,this._$AN=void 0,this.element=n,this.name=e,this._$AM=i,this.options=s,r.length>2||r[0]!==""||r[1]!==""?(this._$AH=Array(r.length-1).fill(new String),this.strings=r):this._$AH=d}_$AI(n,e=this,r,i){let s=this.strings,o=!1;if(s===void 0)n=xe(this,n,e,0),o=!Ge(n)||n!==this._$AH&&n!==q,o&&(this._$AH=n);else{let l=n,c,m;for(n=s[0],c=0;c<s.length-1;c++)m=xe(this,l[r+c],e,c),m===q&&(m=this._$AH[c]),o||=!Ge(m)||m!==this._$AH[c],m===d?n=d:n!==d&&(n+=(m??"")+s[c+1]),this._$AH[c]=m}o&&!i&&this.j(n)}j(n){n===d?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,n??"")}},pt=class extends we{constructor(){super(...arguments),this.type=3}j(n){this.element[this.name]=n===d?void 0:n}},ut=class extends we{constructor(){super(...arguments),this.type=4}j(n){this.element.toggleAttribute(this.name,!!n&&n!==d)}},mt=class extends we{constructor(n,e,r,i,s){super(n,e,r,i,s),this.type=5}_$AI(n,e=this){if((n=xe(this,n,e,0)??d)===q)return;let r=this._$AH,i=n===d&&r!==d||n.capture!==r.capture||n.once!==r.once||n.passive!==r.passive,s=n!==d&&(r===d||i);i&&this.element.removeEventListener(this.name,this,r),s&&this.element.addEventListener(this.name,this,n),this._$AH=n}handleEvent(n){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,n):this._$AH.handleEvent(n)}},ht=class{constructor(n,e,r){this.element=n,this.type=6,this._$AN=void 0,this._$AM=e,this.options=r}get _$AU(){return this._$AM._$AU}_$AI(n){xe(this,n)}},Rn={M:zt,P:te,A:Ut,C:1,L:Sn,R:dt,D:Cn,V:xe,I:Oe,H:we,N:ut,U:mt,B:pt,F:ht},yi=Bt.litHtmlPolyfillSupport;yi?.(Ye,Oe),(Bt.litHtmlVersions??=[]).push("3.3.3");var An=(t,n,e)=>{let r=e?.renderBefore??n,i=r._$litPart$;if(i===void 0){let s=e?.renderBefore??null;r._$litPart$=i=new Oe(n.insertBefore(Qe(),s),s,void 0,e??{})}return i._$AI(t),i};var Vt=globalThis,w=class extends ee{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let n=super.createRenderRoot();return this.renderOptions.renderBefore??=n.firstChild,n}update(n){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(n),this._$Do=An(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return q}};w._$litElement$=!0,w.finalized=!0,Vt.litElementHydrateSupport?.({LitElement:w});var xi=Vt.litElementPolyfillSupport;xi?.({LitElement:w});(Vt.litElementVersions??=[]).push("4.2.2");var _=t=>(n,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(t,n)}):customElements.define(t,n)};var wi={attribute:!0,type:String,converter:Ke,reflect:!1,hasChanged:lt},$i=(t=wi,n,e)=>{let{kind:r,metadata:i}=e,s=globalThis.litPropertyMetadata.get(i);if(s===void 0&&globalThis.litPropertyMetadata.set(i,s=new Map),r==="setter"&&((t=Object.create(t)).wrapped=!0),s.set(e.name,t),r==="accessor"){let{name:o}=e;return{set(l){let c=n.get.call(this);n.set.call(this,l),this.requestUpdate(o,c,t,!0,l)},init(l){return l!==void 0&&this.C(o,void 0,t,l),l}}}if(r==="setter"){let{name:o}=e;return function(l){let c=this[o];n.call(this,l),this.requestUpdate(o,c,t,!0,l)}}throw Error("Unsupported decorator location: "+r)};function v(t){return(n,e)=>typeof e=="object"?$i(t,n,e):((r,i,s)=>{let o=i.hasOwnProperty(s);return i.constructor.createProperty(s,r),o?Object.getOwnPropertyDescriptor(i,s):void 0})(t,n,e)}function b(t){return v({...t,state:!0,attribute:!1})}var $e=(t,n,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof n!="object"&&Object.defineProperty(t,n,e),e);function En(t,n){return(e,r,i)=>{let s=o=>o.renderRoot?.querySelector(t)??null;if(n){let{get:o,set:l}=typeof r=="object"?e:i??(()=>{let c=Symbol();return{get(){return this[c]},set(m){this[c]=m}}})();return $e(e,r,{get(){let c=o.call(this);return c===void 0&&(c=s(this),(c!==null||this.hasUpdated)&&l.call(this,c)),c}})}return $e(e,r,{get(){return s(this)}})}}var T=k`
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
`,oe=k`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var ke=class extends w{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};ke.styles=[T,oe,k`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],p([v()],ke.prototype,"text",2),p([v({type:Boolean,reflect:!0,attribute:"on-sidebar"})],ke.prototype,"onSidebar",2),ke=p([_("erpl-section-label")],ke);var ae=class extends Event{constructor(n,e,r,i){super("context-request",{bubbles:!0,composed:!0}),this.context=n,this.contextTarget=e,this.callback=r,this.subscribe=i??!1}};var Pe=class{constructor(n,e,r,i){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(s,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=s,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(s,o)),this.unsubscribe=o},this.host=n,e.context!==void 0){let s=e;this.context=s.context,this.callback=s.callback,this.subscribe=s.subscribe??!1}else this.context=e,this.callback=r,this.subscribe=i??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new ae(this.context,this.host,this.t,this.subscribe))}};var gt=class{get value(){return this.o}set value(n){this.setValue(n)}setValue(n,e=!1){let r=e||!Object.is(n,this.o);this.o=n,r&&this.updateObservers()}constructor(n){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:r}]of this.subscriptions)e(this.o,r)},n!==void 0&&(this.value=n)}addCallback(n,e,r){if(!r)return void n(this.value);this.subscriptions.has(n)||this.subscriptions.set(n,{disposer:()=>{this.subscriptions.delete(n)},consumerHost:e});let{disposer:i}=this.subscriptions.get(n);n(this.value,i)}clearCallbacks(){this.subscriptions.clear()}};var Ht=class extends Event{constructor(n,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=n,this.contextTarget=e}},De=class extends gt{constructor(n,e,r){super(e.context!==void 0?e.initialValue:r),this.onContextRequest=i=>{if(i.context!==this.context)return;let s=i.contextTarget??i.composedPath()[0];s!==this.host&&(i.stopPropagation(),this.addCallback(i.callback,s,i.subscribe))},this.onProviderRequest=i=>{if(i.context!==this.context||(i.contextTarget??i.composedPath()[0])===this.host)return;let s=new Set;for(let[o,{consumerHost:l}]of this.subscriptions)s.has(o)||(s.add(o),l.dispatchEvent(new ae(this.context,l,o,!0)));i.stopPropagation()},this.host=n,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new Ht(this.context,this.host))}};function Jt({context:t}){return(n,e)=>{let r=new WeakMap;if(typeof e=="object")return{get(){return n.get.call(this)},set(i){return r.get(this).setValue(i),n.set.call(this,i)},init(i){return r.set(this,new De(this,{context:t,initialValue:i})),i}};{n.constructor.addInitializer((o=>{r.set(o,new De(o,{context:t}))}));let i=Object.getOwnPropertyDescriptor(n,e),s;if(i===void 0){let o=new WeakMap;s={get(){return o.get(this)},set(l){r.get(this).setValue(l),o.set(this,l)},configurable:!0,enumerable:!0}}else{let o=i.set;s={...i,set(l){r.get(this).setValue(l),o?.call(this,l)}}}return void Object.defineProperty(n,e,s)}}}function O({context:t,subscribe:n}){return(e,r)=>{typeof r=="object"?r.addInitializer((function(){new Pe(this,{context:t,callback:i=>{e.set.call(this,i)},subscribe:n})})):e.constructor.addInitializer((i=>{new Pe(i,{context:t,callback:s=>{i[r]=s},subscribe:n})}))}}var le=["used-by","depends-on","upstream","downstream","lineage","drivers"],Wt=["graph","table"],Kt={name:"discover"};function Ci(t){let[n="",e=""]=t.split("?",2),r=new URLSearchParams(e),i;try{i=n.split("/").filter(Boolean).map(decodeURIComponent)}catch{return Kt}let[s,o,l]=i;if(i.length===0){let c=r.get("domain");return c?{name:"discover",domain:c}:Kt}if(s==="admin"&&i.length===2&&o==="sync")return{name:o};if(s==="admin"&&i.length===2&&o==="feed"){let c=r.get("entity");return c?{name:o,entity:c}:{name:o}}if(s==="curate"&&o&&i.length===2)return{name:"curate",id:o};if(s==="entity"&&o&&i.length===2)return{name:"entity",id:o};if(s==="entity"&&o&&i.length===3&&l==="relate"){let c=le.find(y=>y===r.get("lens")),m=Wt.find(y=>y===r.get("view"));return{name:"relate",id:o,...c&&{lens:c},...m&&{view:m}}}return Kt}function N(t){switch(t.name){case"discover":return t.domain?`/?${new URLSearchParams({domain:t.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(t.id)}`;case"relate":{let n=new URLSearchParams({...t.lens&&{lens:t.lens},...t.view&&{view:t.view}}).toString();return`/entity/${encodeURIComponent(t.id)}/relate${n&&`?${n}`}`}case"curate":return`/curate/${encodeURIComponent(t.id)}`;case"sync":return"/admin/sync";case"feed":return t.entity?`/admin/feed?${new URLSearchParams({entity:t.entity})}`:"/admin/feed"}}var ft=class{constructor(n=window){this.win=n;this.listeners=new Set;this.onPopState=()=>this.show(this.address());this.current=this.address(),n.addEventListener("popstate",this.onPopState)}get route(){return this.current}navigate(n,{replace:e=!1}={}){this.win.history[e?"replaceState":"pushState"](null,"",N(n)),this.show(n)}subscribe(n){return this.listeners.add(n),()=>this.listeners.delete(n)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return Ci(this.win.location.pathname+this.win.location.search)}show(n){this.current=n;for(let e of this.listeners)e(n)}};var _i=/^(\d{4}-\d\d-\d\d)[ T](\d\d:\d\d(?::\d\d(?:\.\d+)?)?)Z?$/;function Ce(t){let n=_i.exec(t??"");if(!n)return null;let e=new Date(`${n[1]}T${n[2].slice(0,8)}Z`);return Number.isNaN(e.getTime())?null:e}var vt=t=>String(t).padStart(2,"0");function Ti(t){return new Intl.DateTimeFormat("en-GB",{timeZoneName:"short"}).formatToParts(t).find(e=>e.type==="timeZoneName")?.value??""}function Xe(t){let n=Ce(t);return n?`${vt(n.getHours())}:${vt(n.getMinutes())} ${Ti(n)}`:t??""}function ne(t){let n=Ce(t);return n?`${`${n.getFullYear()}-${vt(n.getMonth()+1)}-${vt(n.getDate())}`} ${Xe(t)}`:t??""}function bt(t,n){let e=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate()),r=Math.round((e(n)-e(t))/864e5);return r===0?"today":r===1?"yesterday":r>1&&r<=7?`${r} days ago`:new Date(e(t)).toISOString().slice(0,10)}function On(t){return["changed","added","removed","unchanged"].filter(e=>(t[e]??0)>0).map(e=>`${t[e]} ${e}`).join(" · ")||"No changes"}var Si={uses:"uses",uses_iobj:"uses",unit_of:"Unit",exception_ref:"Exception aggregation reference",hcpr_input:"Input",reference:"Reference characteristic",noncumulative_flow:"Non-cumulative flow",trfn_lookup:"Lookup",lineage:"Data flow",xref:"Cross-reference","elem-provider":"Query provider",fk:"Foreign key"};function Pn(t){let n=t.replace(/[_-]+/g," ");return Si[t]??n.charAt(0).toUpperCase()+n.slice(1)}var Qt="erpl-navigate";function V(t,n){t.dispatchEvent(new CustomEvent(Qt,{detail:{route:n},bubbles:!0,composed:!0}))}function L(t,n,e){n.button!==0||n.metaKey||n.ctrlKey||n.shiftKey||n.altKey||(n.preventDefault(),V(t,e))}var E=Symbol.for("erpl-adt-transport");var Ri=["ABAP","DDIC","CDS","BW"],Ai=t=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${Ze`<path d=${t} />`}</svg>`,Gt={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},Q=class extends w{constructor(){super(...arguments);this.route={name:"discover"};this.failure="";this.request=0;this.onFocus=()=>void this.load()}connectedCallback(){super.connectedCallback(),window.addEventListener("focus",this.onFocus)}disconnectedCallback(){window.removeEventListener("focus",this.onFocus),super.disconnectedCallback()}updated(e){e.has("transport")&&(this.stats=void 0,this.types=void 0,this.failure=""),(e.has("transport")||e.has("route"))&&this.load()}async load(){let e=this.transport,r=++this.request;if(e)try{let[i,s]=await Promise.all([e.stats(),e.objectTypes()]);if(r!==this.request)return;this.stats=i,this.types=s,this.failure=""}catch(i){if(r!==this.request)return;this.failure=i instanceof Error?i.message:String(i)}}render(){let{route:e,stats:r}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${Ze`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:Gt.discover,current:e.name==="entity"||e.name==="discover"&&!e.domain,count:r?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:Gt.sync,current:e.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:Gt.feed,current:e.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${Ri.map(i=>{let s=this.count(i);return this.link({name:"discover",domain:i},i,{current:e.name==="discover"&&e.domain===i,count:s,empty:s===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(r=>r.domain===e).reduce((r,i)=>r+i.count,0)}link(e,r,i){return a`<a
      href=${N(e)}
      class=${i.empty?"empty":""}
      aria-current=${i.current?"page":d}
      @click=${s=>L(this,s,e)}
    >
      ${i.icon?Ai(i.icon):d}
      <span class="label">${r}</span>
      ${i.count===void 0?d:a`<span class="count">${i.count}</span>`}
      ${i.extra??d}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return d;let r=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${r} title=${r}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return d;let{systemSid:e,systemSids:r,schemaVersion:i,cacheSyncedAt:s}=this.stats,o=[e??(r.length>1?`${r.length} systems`:""),i?`schema v${i}`:"",s?`synced ${Xe(s)}`:""].filter(Boolean);return o.length===0?d:a`<footer title=${s?ne(s):d}>${o.join(" · ")}</footer>`}};Q.styles=[T,k`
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
    `],p([O({context:E,subscribe:!0}),v({attribute:!1})],Q.prototype,"transport",2),p([v({attribute:!1})],Q.prototype,"route",2),p([b()],Q.prototype,"stats",2),p([b()],Q.prototype,"types",2),p([b()],Q.prototype,"failure",2),Q=p([_("erpl-sidebar")],Q);var et="erpl-adt-ui.";function nt(t,n,e){return Math.round(Math.max(n,Math.min(t,e)))}function tt(t,n){try{return t(n??globalThis.localStorage)}catch{return}}function Ei(t,n){let e=tt(r=>r.getItem(et+t),n);return e&&/^[1-9]\d{0,4}$/.test(e)?Number(e):void 0}var Oi={ArrowLeft:"ArrowRight",ArrowRight:"ArrowLeft",ArrowDown:"ArrowUp"};function Dn(t,{shift:n,grows:e,size:r,min:i,max:s}){if(t==="Home")return i;if(t==="End")return nt(s,i,s);let o=n?50:10;if(t===e)return nt(r+o,i,s);if(t===Oi[e])return nt(r-o,i,s)}var re=class{constructor(n){this.spec=n;this.listeners=new Set;this.wanted=Ei(n.name),this.collapsed=tt(e=>e.getItem(`${et}collapsed.${n.name}`))==="1"}subscribe(n){return this.listeners.add(n),()=>this.listeners.delete(n)}changed(){for(let n of this.listeners)n()}get min(){return this.spec.min}get max(){return Math.max(this.spec.min,Math.round(this.spec.max()))}get size(){let n=this.wanted??this.spec.initial;return n===void 0?void 0:nt(n,this.min,this.max)}set(n,e=!0){this.wanted=nt(n,this.min,this.max),e&&tt(r=>r.setItem(et+this.spec.name,String(this.wanted))),this.changed()}reset(){this.wanted=void 0,tt(n=>n.removeItem(et+this.spec.name)),this.collapse(!1)}collapse(n){this.collapsed=n;let e=`${et}collapsed.${this.spec.name}`;tt(r=>n?r.setItem(e,"1"):r.removeItem(e)),this.changed()}};var H=class extends w{constructor(){super(...arguments);this.label="";this.pane="before";this.collapsible="";this.dragging=!1}connectedCallback(){super.connectedCallback(),this.follow()}disconnectedCallback(){this.unsubscribe?.(),this.unsubscribe=void 0,super.disconnectedCallback()}willUpdate(e){e.has("panel")&&this.follow()}follow(){this.unsubscribe?.(),this.unsubscribe=this.panel?.subscribe(()=>this.requestUpdate())}get grows(){return this.pane==="above"?"ArrowDown":this.pane==="before"?"ArrowRight":"ArrowLeft"}current(){return this.panel?.size??this.now??this.panel?.min??0}at(e){return this.pane==="above"?e.clientY:e.clientX}down(e){if(e.button!==0||!this.panel)return;e.preventDefault(),e.currentTarget.setPointerCapture?.(e.pointerId);let i=this.panel.collapsed?this.panel.min:this.current();this.drag={pointer:e.pointerId,from:this.at(e),size:i,moved:!1},this.dragging=!0}move(e){let r=this.drag;if(!r||e.pointerId!==r.pointer||!this.panel)return;let i=this.at(e)-r.from;!i&&!r.moved||(r.moved=!0,this.panel.collapsed&&this.panel.collapse(!1),this.panel.set(r.size+(this.pane==="after"?-i:i),!1))}up(e){let r=this.drag;!r||e.pointerId!==r.pointer||(this.drag=void 0,this.dragging=!1,r.moved&&this.panel&&this.panel.set(this.current()))}key(e){let r=this.panel;if(!r||e.altKey||e.ctrlKey||e.metaKey)return;if(e.key==="Enter"){e.preventDefault(),r.reset();return}let i=Dn(e.key,{shift:e.shiftKey,grows:this.grows,size:this.current(),min:r.min,max:r.max});i!==void 0&&(e.preventDefault(),r.collapsed?r.collapse(!1):r.set(i))}renderToggle(e){if(!this.collapsible)return d;let r=`${e.collapsed?"Expand":"Collapse"} ${this.collapsible}`,i=this.pane==="before"!==e.collapsed;return a`<button type="button" aria-label=${r} title=${r} aria-expanded=${String(!e.collapsed)}
      @click=${()=>e.collapse(!e.collapsed)}>
      <svg viewBox="0 0 10 10" aria-hidden="true">${Ze`<path d=${i?"M6.5 1.5L3 5l3.5 3.5":"M3.5 1.5L7 5L3.5 8.5"} />`}</svg>
    </button>`}render(){let e=this.panel;if(!e)return d;this.toggleAttribute("data-collapsed",e.collapsed);let r=e.collapsed?0:this.current();return a`<div
        class="handle ${this.dragging?"dragging":""}"
        role="separator"
        tabindex="0"
        aria-orientation=${this.pane==="above"?"horizontal":"vertical"}
        aria-label=${this.label}
        aria-valuenow=${r}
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
      ${this.renderToggle(e)}`}};H.styles=[T,k`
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
    `],p([v({attribute:!1})],H.prototype,"panel",2),p([v()],H.prototype,"label",2),p([v({reflect:!0})],H.prototype,"pane",2),p([v()],H.prototype,"collapsible",2),p([v({attribute:!1})],H.prototype,"now",2),p([v({attribute:!1})],H.prototype,"limit",2),p([b()],H.prototype,"dragging",2),H=p([_("erpl-splitter")],H);var ie={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},Me=t=>(...n)=>({_$litDirective$:t,values:n}),ce=class{constructor(n){}get _$AU(){return this._$AM._$AU}_$AT(n,e,r){this._$Ct=n,this._$AM=e,this._$Ci=r}_$AS(n,e){return this.update(n,e)}update(n,e){return this.render(...e)}};var{I:Pi}=Rn,Mn=t=>t;var Ln=t=>t.strings===void 0,Nn=()=>document.createComment(""),Ne=(t,n,e)=>{let r=t._$AA.parentNode,i=n===void 0?t._$AB:n._$AA;if(e===void 0){let s=r.insertBefore(Nn(),i),o=r.insertBefore(Nn(),i);e=new Pi(s,o,t,t.options)}else{let s=e._$AB.nextSibling,o=e._$AM,l=o!==t;if(l){let c;e._$AQ?.(t),e._$AM=t,e._$AP!==void 0&&(c=t._$AU)!==o._$AU&&e._$AP(c)}if(s!==i||l){let c=e._$AA;for(;c!==s;){let m=Mn(c).nextSibling;Mn(r).insertBefore(c,i),c=m}}}return e},de=(t,n,e=t)=>(t._$AI(n,e),t),Di={},Le=(t,n=Di)=>t._$AH=n,jn=t=>t._$AH,yt=t=>{t._$AR(),t._$AA.remove()};var Yt=Me(class extends ce{constructor(t){if(super(t),t.type!==ie.PROPERTY&&t.type!==ie.ATTRIBUTE&&t.type!==ie.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!Ln(t))throw Error("`live` bindings can only contain a single expression")}render(t){return t}update(t,[n]){if(n===q||n===d)return n;let e=t.element,r=t.name;if(t.type===ie.PROPERTY){if(n===e[r])return q}else if(t.type===ie.BOOLEAN_ATTRIBUTE){if(!!n===e.hasAttribute(r))return q}else if(t.type===ie.ATTRIBUTE&&e.getAttribute(r)===n+"")return q;return Le(t),n}});var xt="erpl-entity",pe="erpl-title";function _e(t,n,e){t.dispatchEvent(new CustomEvent(n,{detail:e,bubbles:!0,composed:!0}))}var ue=class extends w{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:d}
      </div>
      <slot name="actions"></slot>
    </div>`}};ue.styles=[T,k`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],p([v()],ue.prototype,"title",2),p([v()],ue.prototype,"subtitle",2),p([v({type:Boolean,reflect:!0})],ue.prototype,"entity",2),ue=p([_("erpl-page-header")],ue);var je=class extends w{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};je.styles=[T,k`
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
    `],p([v({reflect:!0})],je.prototype,"kind",2),je=p([_("erpl-pill")],je);var Zt=["Public","Internal","Confidential"],Mi=["definition","owner","lob","confidentiality"],Ni=t=>Zt.find(n=>n.toLowerCase()===t.toLowerCase())??t,Li=t=>({definition:t.bizDefinition??"",owner:t.bizOwner??"",lob:t.bizLob??"",confidentiality:Ni(t.bizConfidentiality??"")}),In=t=>t instanceof Error?t.message:String(t),J=class extends w{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error="";this.saved=!1;this.onUnload=e=>{this.dirty&&e.preventDefault()}}get dirty(){return!this.saved&&!!this.entity&&Object.keys(this.changes()).length>0}connectedCallback(){super.connectedCallback(),window.addEventListener("beforeunload",this.onUnload)}disconnectedCallback(){window.removeEventListener("beforeunload",this.onUnload),super.disconnectedCallback()}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:r}=this;if(this.entity=void 0,this.saved=!1,this.saving=!1,this.error="",!e||!r)return;let i=()=>e===this.transport&&r===this.entityId;try{let s=await e.getEntity(r);if(!i())return;s&&(this.initial=this.draft=Li(s)),this.entity=s,s&&_e(this,pe,{title:s.technicalName})}catch(s){i()&&(this.error=In(s))}}changes(){let e={};for(let r of Mi){let i=this.draft[r].trim();i!==this.initial[r].trim()&&(e[r]=i)}return e}back(){V(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:r,entityId:i}=this,s=this.changes();if(!(!r||this.saving||Object.keys(s).length===0)){this.saving=!0,this.error="";try{await r.annotate(i,s),i===this.entityId&&(this.saved=!0,this.back())}catch(o){i===this.entityId&&(this.error=`Save failed: ${In(o)}`)}finally{i===this.entityId&&(this.saving=!1)}}}edit(e){return r=>{this.draft={...this.draft,[e]:r.target.value}}}line(e,r){return a`<div>
      <label for=${e}>${r}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${Yt(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,r=["",...Zt,...e&&!Zt.includes(e)?[e]:[]];return a`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit("confidentiality")}>
        ${r.map(i=>a`<option value=${i}>${i||"(unset)"}</option>`)}
      </select>
    </div>`}renderForm(){let e=Object.keys(this.changes()).length>0;return a`<form @submit=${this.save}>
      <div class="panel">
        <div>
          <label for="definition">Definition</label>
          <textarea
            id="definition"
            name="definition"
            rows="4"
            .value=${Yt(this.draft.definition)}
            @input=${this.edit("definition")}
          ></textarea>
        </div>
        ${this.line("owner","Owner")} ${this.line("lob","Line of business")} ${this.renderSelect()}
      </div>
      <div class="actions">
        ${e?a`<erpl-pill kind="warning">Unsaved changes</erpl-pill>`:d}
        <span class="spacer"></span>
        <button type="button" ?disabled=${this.saving} @click=${this.back}>Cancel</button>
        <button type="submit" class="primary" ?disabled=${!e||this.saving}>Save</button>
      </div>
    </form>`}render(){let{entity:e}=this,r=e?[e.domain,e.objectType,e.technicalName].join(" · "):"";return a`
      ${e?a`<erpl-page-header entity title=${e.displayName||e.technicalName} subtitle=${r}>
            </erpl-page-header>
            ${this.renderForm()}`:d}
      ${e===null?a`<p class="muted">Entity not found</p>`:d}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.transport&&this.entityId&&e===void 0&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};J.styles=[T,k`
      :host { max-width: 720px; }
      form { margin-top: var(--space-lg); }
      .panel {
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
    `],p([v({attribute:"entity-id"})],J.prototype,"entityId",2),p([O({context:E,subscribe:!0}),v({attribute:!1})],J.prototype,"transport",2),p([b()],J.prototype,"entity",2),p([b()],J.prototype,"initial",2),p([b()],J.prototype,"draft",2),p([b()],J.prototype,"saving",2),p([b()],J.prototype,"error",2),J=p([_("erpl-curate")],J);var wt=Me(class extends ce{constructor(){super(...arguments),this.key=d}render(t,n){return this.key=t,n}update(t,[n,e]){return n!==this.key&&(Le(t),this.key=n),e}});var Bn=(t,n,e)=>{let r=new Map;for(let i=n;i<=e;i++)r.set(t[i],i);return r},zn=Me(class extends ce{constructor(t){if(super(t),t.type!==ie.CHILD)throw Error("repeat() can only be used in text expressions")}dt(t,n,e){let r;e===void 0?e=n:n!==void 0&&(r=n);let i=[],s=[],o=0;for(let l of t)i[o]=r?r(l,o):o,s[o]=e(l,o),o++;return{values:s,keys:i}}render(t,n,e){return this.dt(t,n,e).values}update(t,[n,e,r]){let i=jn(t),{values:s,keys:o}=this.dt(n,e,r);if(!Array.isArray(i))return this.ut=o,s;let l=this.ut??=[],c=[],m,y,f=0,h=i.length-1,x=0,C=s.length-1;for(;f<=h&&x<=C;)if(i[f]===null)f++;else if(i[h]===null)h--;else if(l[f]===o[x])c[x]=de(i[f],s[x]),f++,x++;else if(l[h]===o[C])c[C]=de(i[h],s[C]),h--,C--;else if(l[f]===o[C])c[C]=de(i[f],s[C]),Ne(t,c[C+1],i[f]),f++,C--;else if(l[h]===o[x])c[x]=de(i[h],s[x]),Ne(t,i[f],i[h]),h--,x++;else if(m===void 0&&(m=Bn(o,x,C),y=Bn(l,f,h)),m.has(l[f]))if(m.has(l[h])){let P=y.get(o[x]),W=P!==void 0?i[P]:null;if(W===null){let se=Ne(t,i[f]);de(se,s[x]),c[x]=se}else c[x]=de(W,s[x]),Ne(t,i[f],W),i[P]=null;x++}else yt(i[h]),h--;else yt(i[f]),f++;for(;x<=C;){let P=Ne(t,c[C+1]);de(P,s[x]),c[x++]=P}for(;f<=h;){let P=i[f++];P!==null&&yt(P)}return this.ut=o,Le(t,c),q}});var G=class extends w{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let r=new Set(this.open);r.delete(e)||r.add(e),this.open=r}cells(e,r=""){return e.map((i,s)=>a`<div class="cell ${r}" style="flex-grow:${this.columns?.[s]??1}">${i}</div>`)}renderRow(e,r,i){let s=e.detail!==void 0&&e.detail!==null,o=s&&this.open.has(r),l=s?()=>this.toggle(r):e.onClick,c=m=>{m.target!==m.currentTarget||m.key!=="Enter"&&m.key!==" "||(m.preventDefault(),l?.())};return a`<div class="item">
      <div
        class="line row"
        role=${l?"button":d}
        tabindex=${l?"0":d}
        aria-expanded=${s?String(o):d}
        @click=${l??d}
        @keydown=${l?c:d}
      >
        ${i?a`<span class="chevron" aria-hidden="true">${s?o?"▾":"▸":""}</span>`:d}
        ${this.cells(e.cells)}
      </div>
      ${o?a`<div class="detail">${e.detail}</div>`:d}
    </div>`}render(){let e=this.rows.some(r=>r.detail!==void 0&&r.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${e?a`<span class="chevron"></span>`:d}
            ${this.cells(this.header.map(r=>r.toUpperCase()),"caps")}
          </div>`:d}
      ${zn(this.rows,(r,i)=>r.id??`#${i}`,(r,i)=>this.renderRow(r,r.id??`#${i}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:d}
    `}};G.styles=[T,oe,k`
      .line { display: flex; align-items: center; gap: var(--space-sm); min-height: 30px; padding: 5px 0; }
      .cell { flex-basis: 0; min-width: 0; overflow-wrap: anywhere; }
      .chevron { width: 12px; flex: none; color: var(--ink-subtle); }
      .head { border-bottom: 1px solid var(--line); }
      .item + .item { border-top: 1px solid var(--line); }
      .row[tabindex] { cursor: pointer; }
      .row[tabindex]:hover { background: var(--inset-bg); }
      .detail { background: var(--inset-bg); padding: var(--space-xs) var(--space-sm) var(--space-xs) 24px; }
      .empty { padding: var(--space-xs) 0; color: var(--ink-subtle); }
    `],p([v({attribute:!1})],G.prototype,"header",2),p([v({attribute:!1})],G.prototype,"rows",2),p([v({attribute:!1})],G.prototype,"columns",2),p([v({attribute:"empty-text"})],G.prototype,"emptyText",2),p([b()],G.prototype,"open",2),G=p([_("erpl-divided-table")],G);var Ie=class extends w{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(e=>a`<dt class="muted">${e.label}</dt><dd class="${e.mono?"mono":""} ${e.multiline?"multiline":""}">${e.value??""}</dd>`)}
    </dl>`}};Ie.styles=[T,k`
      dl { display: grid; grid-template-columns: var(--kv-key-width, 160px) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
      .multiline { white-space: pre-wrap; }
    `],p([v({attribute:!1})],Ie.prototype,"entries",2),Ie=p([_("erpl-kv-table")],Ie);var Te=t=>t.filter(n=>n.value!==null&&n.value!==void 0&&n.value!=="");function $t(t,n){return t===null?null:t?n?`Yes (${n})`:"Yes":"No"}function Xt(t){return t.constant!==null?`constant '${t.constant}'`:t.source??(t.isNull?"null":"")}function Un(t){let n=Array.from({length:Math.max(t.leftFields.length,t.rightFields.length)},(r,i)=>`${t.leftFields[i]??"?"} = ${t.rightFields[i]??"?"}`).join(", "),e=Object.entries(t.properties).map(([r,i])=>`${r} ${i}`);return[n,...e].filter(Boolean).join(" · ")}function Be(t,n){return t?n?a`${t} (${n})`:t:null}function Fn(t,n){return[t.formula,t.constant!==null?`constant '${t.constant}'`:null,t.lookupObject!==null?a`${["lookup",t.lookupType].filter(Boolean).join(" ")} ${n(t.lookupObject)}`:null,[t.routineClass,t.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((r,i)=>a`${i?" · ":""}${r}`)}function qn(t){return[t.kind,[t.className,t.method].filter(Boolean).join("=>"),t.field].filter(Boolean).join(" · ")}function Vn(t,{block:n,name:e}){let r=Te([{label:"Type",value:t.type},{label:"Source",value:Be(e(t.sourceName),t.sourceType),mono:!0},{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Target",value:Be(e(t.targetName),t.targetType),mono:!0},{label:"Update mode",value:t.updateMode},{label:"Semantic group",value:t.semanticGroup.join(", "),mono:!0},{label:"Filter routine",value:t.filterRoutine,mono:!0},...t.settings.map(([s,o])=>({label:s,value:o,mono:!0})),{label:"Program flow",value:t.flow.join(" → ")}]),i=t.filters.map((s,o)=>({id:`filter-${o}`,cells:[a`<span class="mono">${s.field}</span>`,a`<span class="mono">${s.condition}</span>`,s.selected?"Yes":""],detail:s.routine?a`<pre class="mono" style="margin:0;overflow-x:auto">${s.routine}</pre>`:void 0}));return[n("dtp","Data transfer process",a`<erpl-kv-table .entries=${r}></erpl-kv-table>`),i.length?n("dtp-filters","Filters",a`<erpl-divided-table
          .header=${["Field","Selection","Selected"]}
          .columns=${[2,4,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}function Hn(t,{block:n}){let e=Te([{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Type",value:t.type},{label:"Delta process",value:t.deltaProcess,mono:!0},{label:"Application component",value:t.applicationComponent,mono:!0},{label:"Adapter",value:t.adapter,mono:!0},...t.delta.map(([s,o])=>({label:s,value:o,mono:!0}))]),r=t.segments.map(s=>({id:s.id,cells:[a`<span class="mono">${s.id}</span>`,s.description,[s.psaVersion&&`PSA version ${s.psaVersion}`,(s.dateFrom||s.dateTo)&&`valid ${s.dateFrom??""} – ${s.dateTo??""}`,s.language&&`language ${s.language}`].filter(Boolean).join(" · ")]})),i=t.fields.map(s=>({id:s.name,cells:[a`<span class="mono">${s.name}</span>`,s.dataType,a`<span class="mono">${s.conversion}</span>`,s.transfer===null?"":s.transfer?"Yes":"No"]}));return[n("rsds","DataSource",a`<erpl-kv-table .entries=${e}></erpl-kv-table>`),r.length?n("segments","Segments",a`<erpl-divided-table
          .header=${["Segment","Description","Technical"]}
          .columns=${[1,2,4]}
          .rows=${r}
        ></erpl-divided-table>`):d,i.length?n("rsds-fields","Transfer and conversion",a`<erpl-divided-table
          .header=${["Field","Type","Conversion","Transfer"]}
          .columns=${[3,1,1,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}var ji={rows:"Rows",columns:"Columns",free:"Free"},Ii={CharacteristicValue:"characteristic value",HierarchyNodes:"hierarchy nodes",Hierarchy:"hierarchy",Formula:"formula",Text:"text",SingleValue:"single value",SeveralSingleValues:"several single values",Interval:"interval",SelectionOption:"selection option",Optional:"optional",Mandatory:"mandatory",MandatoryWithInitial:"mandatory, initial allowed",UserEntry:"manual entry",SAPExit:"SAP exit",CustomerExit:"customer exit",ReplacementPath:"replacement path",Authorization:"authorization"},Jn=(...t)=>t.filter(Boolean).map(n=>Ii[n]??n).join(" · "),Bi={good:"--success-dot",critical:"--warning-dot",bad:"--danger"},zi=({rank:t,severity:n,range:e})=>a`<div>
  <span aria-hidden="true" style="display:inline-block;width:8px;height:8px;margin-right:6px;border-radius:50%;
    background:var(${Bi[n??""]??"--ink-subtle"})"></span>Level ${t??"?"}${n?` (${n})`:""}: ${e}</div>`,Se=t=>a`<span class="mono">${t}</span>`,Ui=(t,{name:n})=>({id:t.name,cells:[a`<div class="mono">${t.name}</div>${t.description?a`<div class="meta">${t.description}</div>`:d}`,Se(n(t.infoObject)),Jn(t.type,t.represents),Jn(t.inputType,t.processing),Se(t.defaults.join(", "))]});function Kn(t,n){let{block:e,name:r}=n,i=(s,o,l,c,m)=>m.length?e(s,o,a`<erpl-divided-table
          .header=${l}
          .columns=${c}
          .rows=${m}
        ></erpl-divided-table>`):d;return[e("query","Query",a`<erpl-kv-table
      .entries=${t.infoProvider?[{label:"Provider",value:r(t.infoProvider),mono:!0}]:[]}
    ></erpl-kv-table>`),i("axes","Rows, columns, free characteristics",["Axis","Characteristic","Description"],[1,3,4],t.characteristics.map(s=>({id:`${s.axis}/${s.name}`,cells:[ji[s.axis],Se(s.structure?s.name:r(s.name)),s.title]}))),i("filters","Filters and default values",["Characteristic","Selection","Kind"],[2,5,1],t.filters.map((s,o)=>({id:`${o}/${s.name}`,cells:[Se(r(s.name)),Se(s.condition),s.kind]}))),i("variables","Variables",["Variable","InfoObject","Type","Entry","Default"],[6,5,5,5,3],t.variables.map(s=>Ui(s,n))),i("keyfigures","Key figures",["Key figure","Kind","Definition"],[6,3,10],t.keyFigures.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.name,s.kind,Se(s.exception&&!s.definition?.includes("[exception")?`${s.definition??""} [exception: ${s.exception}]`:s.definition)]}))),i("conditions","Conditions",["Condition","Rule"],[3,5],t.conditions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.active?s.name:`${s.name} (inactive)`,Se(s.rules.join("; "))]}))),i("exceptions","Exceptions",["Exception","Key figure","Alert levels"],[3,3,5],t.exceptions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.active?s.name:`${s.name} (inactive)`,s.keyFigures.join(", "),s.levels.map(zi)]})))]}var kt=()=>({refs:new Map,inputs:new Map});var Fi=new Set(["lineage","xref","elem-provider"]);async function Wn(t){let n=await t(),e=[...n.edges];for(;n.nextCursor!==null;)n=await t(n.nextCursor),e.push(...n.edges);return e}async function Qn(t,n){let e=kt(),{id:r,bw:i}=n,s=i&&(i.query||i.trfn||i.dtp);if(!i||!(i.infoObject||i.hcpr||s))return e;let o=async()=>{let c=await Wn(m=>t.edgesFrom(r,{maxResults:500,cursor:m}));for(let m of c)m.resolution==="resolved"&&m.toTechnicalName&&e.refs.set(m.toTechnicalName,m.toId)},l=async()=>{let c=await Wn(m=>t.whereUsed(r,{maxResults:500,cursor:m}));for(let m of c)m.fromTechnicalName&&(m.kind==="hcpr_input"?e.inputs.set(m.fromTechnicalName,m.fromId):s&&Fi.has(m.kind)&&e.refs.set(m.fromTechnicalName,m.fromId))};return await Promise.allSettled([o(),i.hcpr||s?l():Promise.resolve()]),e}var qi=200;function Vi(t){let[n="",e]=t.split("@"),r=n.split(".").join(" › ");return e?`Attribute ${e} of ${r}`:`Element ${r}`}var Hi={NAV:"navigation",DIS:"display"},Y=class extends w{constructor(){super(...arguments);this.references=kt();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:r}=this;if(this.references=kt(),!e||!r)return;let i=await Qn(r,e);e===this.entity&&r===this.transport&&(this.references=i)}name(e,r=this.references.refs){if(!e)return e;let i=r.get(e);if(!i)return e;let s={name:"entity",id:i};return a`<a href=${N(s)} @click=${o=>L(this,o,s)}>${e}</a>`}block(e,r,i){return a`<section data-block=${e}>
      <erpl-section-label .text=${r}></erpl-section-label>
      ${i}
    </section>`}unread(e){if(e.schemaComplete)return d;let r=Math.max(e.unknownPartsTotal,e.unknownParts.length),i=r?`${r} ${r===1?"part":"parts"} not read`:"Some parts not read",s=r-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${i} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul>${e.unknownParts.map(o=>a`<li>${Vi(o)} <span class="mono meta">${o}</span></li>`)}</ul>
            ${s>0?a`<p class="meta">… and ${s} more</p>`:d}`:d}
    </div>`}missing(e){let r=this.entity?.objectType,i=r==="TRFN"||r==="DTPA";return e.detailsUnavailable===null&&!(i&&!e.trfn&&!e.dtp)?d:this.block("unavailable","Definition",a`<p class="muted" role="note">
      ${e.detailsUnavailable===null?"No definition of this object was read, so its fields and rules are not shown.":`Details not available from this system: ${e.detailsUnavailable}`}
    </p>`)}infoObject(e){let r=e.stockCoverage,i=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),s=(m,y)=>({label:m,value:y&&this.name(y),mono:!0}),o=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:s("Reference characteristic",e.exceptionRefIobj),l=Te([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},o,s("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},s("Inflow",e.inflowIobj),s("Outflow",e.outflowIobj),s("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:r?.periods},{label:"Stock coverage calculation",value:r?.calculationType},s("Stock key figure",r?.stockKeyfigure??null),s("Demand key figure",r?.demandKeyfigure??null),{label:"Time granularity",value:r?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((m,y)=>a`${y?", ":""}${this.name(m)}`):null,mono:!0},{label:"Master data",value:$t(e.hasMasterData)},{label:"Texts",value:$t(e.hasTexts,i)},{label:"Hierarchies",value:$t(e.hasHierarchies,e.hierarchyTimeDependency)}]),c=e.attributes.map(m=>({id:m.name,cells:[a`<span class="mono">${this.name(m.name)}</span>`,[m.type&&(Hi[m.type]??m.type),m.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${m.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${l}></erpl-kv-table>`)}
      ${c.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${c}
          ></erpl-divided-table>`):d}
    `}nodes(e){let r=[...e.nodes];for(let{node:i}of e.inputs)r.some(s=>s.name===i)||r.push({name:i,type:null,isDefault:!1,joins:[]});return r.map(i=>{let s=e.inputs.filter(o=>o.node===i.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(e.mappings.filter(l=>l.node===i.name&&l.input===o.input).length)]}));return this.block(`node-${i.name}`,`${i.type??"node"} ${i.name}`,a`
        ${i.joins.map(o=>a`<p class="join mono">Join: ${Un(o)}</p>`)}
        ${s.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${s}
            ></erpl-divided-table>`:d}
      `)})}mappings(e){if(!e.mappings.length)return d;let r=this.filter.trim().toLowerCase(),i=r?e.mappings.filter(c=>[c.target,Xt(c),c.input,c.node].some(m=>m.toLowerCase().includes(r))):e.mappings,s=new Set(e.mappings.map(c=>c.node)).size>1,o=i.slice(0,qi).map(c=>({id:`${c.node}/${c.input}/${c.target}`,cells:[a`<span class="mono">${this.name(c.target)}</span>`,a`<span class="mono">← ${Xt(c)}</span>`,a`<span class="mono muted">${c.input}</span>`,...s?[a`<span class="mono muted">${c.node}</span>`]:[]]})),l=i.length-o.length;return this.block("mappings","Mappings",a`
      <input
        type="search"
        aria-label="Filter mappings"
        placeholder="Filter ${e.mappings.length} mappings by field or input"
        .value=${this.filter}
        @input=${c=>this.filter=c.target.value}
      />
      <erpl-divided-table
        .header=${["Target","Source","Input",...s?["Node"]:[]]}
        .rows=${o}
        empty-text="No mapping matches"
      ></erpl-divided-table>
      ${l>0?a`<p class="meta">${l} more — narrow the filter.</p>`:d}
    `)}transformation(e){let r=Te([{label:"Source",value:Be(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:Be(this.name(e.targetName),e.targetType),mono:!0}]),i=e.rules.map((o,l)=>({id:`rule-${l}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${Fn(o,c=>this.name(c))}</span>`]})),s=e.routines.map((o,l)=>({id:`routine-${l}`,cells:[a`<span class="mono">${qn(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${r}></erpl-kv-table>`)}
      ${i.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${i}
          ></erpl-divided-table>`):d}
      ${s.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${s}></erpl-divided-table>`):d}
    `}other(e){if(e.infoObject||e.adso||e.hcpr||e.trfn||e.query||e.dtp||e.rsds)return d;let r=Object.keys(e.raw).filter(i=>i!=="schema_complete"&&i!=="details_unavailable"&&!i.startsWith("unknown_parts"));return r.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${r.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):d}render(){let e=this.entity?.bw;if(!e)return d;let r=e.adso?Te([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[],i={block:(s,o,l)=>this.block(s,o,l),name:s=>this.name(s)};return a`
      ${this.missing(e)}
      ${this.unread(e)}
      ${e.query?Kn(e.query,i):d}
      ${e.dtp?Vn(e.dtp,i):d}
      ${e.rsds?Hn(e.rsds,i):d}
      ${e.infoObject?this.infoObject(e.infoObject):d}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${r}></erpl-kv-table>`):d}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:d}
      ${e.trfn?this.transformation(e.trfn):d}
      ${this.other(e)}
    `}};Y.styles=[T,k`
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
    `],p([v({attribute:!1})],Y.prototype,"entity",2),p([O({context:E,subscribe:!0}),v({attribute:!1})],Y.prototype,"transport",2),p([b()],Y.prototype,"references",2),p([b()],Y.prototype,"filter",2),p([b()],Y.prototype,"showUnread",2),Y=p([_("erpl-bw-section")],Y);var B=t=>typeof t=="object"&&t!==null&&!Array.isArray(t),S=t=>B(t)?t:null,$=t=>Array.isArray(t)?t.filter(B):[],g=t=>typeof t=="string"?t:null;function u(t){return typeof t=="string"?t===""?null:t:typeof t=="number"||typeof t=="boolean"?String(t):null}var z=t=>Array.isArray(t)?t.map(u).filter(n=>n!==null):[],R=t=>typeof t=="number"?Math.trunc(t):null,A=t=>typeof t=="boolean"?t:null,Ji=new Set(["aq","id","sap","psa","dtp","ods","odp","sid","abap","hana","bw","ncum","url"]);function rt(t){let e=t.replace(/([a-z0-9])([A-Z])/g,"$1 $2").split(/[\s_]+/).filter(Boolean).map(r=>Ji.has(r.toLowerCase())?r.toUpperCase():r.toLowerCase()).join(" ");return e.charAt(0).toUpperCase()+e.slice(1)}var Ct=t=>t==="true"?"Yes":t==="false"?"No":t;var Ki=7;function Yn(t,n){let e=Ce(t.extractedAt);return[t.domain,t.objectType,t.technicalName,e&&`extracted ${bt(e,n)}`].filter(Boolean).join(" · ")}function Zn(t,n){if(t.bw&&(!t.bw.schemaComplete||t.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(t.isCurated)return{kind:"success",label:"Curated"};let e=Ce(t.extractedAt),r=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate());return e&&(r(n)-r(e))/864e5>Ki?{kind:"neutral",label:"Stale"}:null}var Wi=["Public","Internal","Confidential"];function Qi(t){return Wi.find(e=>e.toLowerCase()===t?.toLowerCase())??t}var Xn=t=>t.filter(n=>!!n.value);function er(t){return Xn([{label:"Definition",value:t.bizDefinition,multiline:!0},{label:"Owner",value:t.bizOwner},{label:"Line of business",value:t.bizLob},{label:"Confidentiality",value:Qi(t.bizConfidentiality)},{label:"Curated by",value:t.bizCuratedBy},{label:"Curated at",value:ne(t.bizCuratedAt)}])}function tr(t){if(!t.dataType)return"";let n=t.notes?.precision,e=t.length??(typeof n=="number"?n:null);return e===null?t.dataType:`${t.dataType}(${t.decimals?`${e},${t.decimals}`:e})`}function Gi(t){return B(t)?[[t.low,t.high].filter(e=>e!==void 0&&e!=="").join(" – "),t.text].filter(Boolean).join(" "):String(t)}var Yi=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function Zi(t){return t.annotations?t.annotations.map(String):Object.entries(t.notes??{}).filter(([n,e])=>!Yi.has(n)&&!(n==="info_object"&&e===t.name)).map(([n,e])=>`${n}: ${typeof e=="object"?JSON.stringify(e):e}`)}var Gn=t=>t.length?a`${t.map(n=>a`<div>${n}</div>`)}`:null;function nr(t){return Xn([{label:"Check table",value:t.checkTable,mono:!0},{label:"Fixed values",value:Gn((t.fixedValues??[]).map(Gi))},{label:"Aggregation",value:t.aggregation},{label:"Unit",value:t.unit,mono:!0},{label:"Exception aggregation",value:t.exceptionAggregation},{label:"Non-cumulative",value:t.nonCumulative?"Yes":null},{label:"Formula",value:t.formula,mono:!0},{label:"Source expression",value:t.sourceExpression,mono:!0},{label:"Annotations",value:Gn(Zi(t)),mono:!0}])}var K=class extends w{constructor(){super(...arguments);this.entityId="";this.readOnly=!1;this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let r=this.renderRoot.querySelector(".more");r&&!e.composedPath().includes(r)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let r=await this.transport.getEntity(this.entityId);if(e!==this.request)return;this.entity=r,_e(this,xt,{id:this.entityId,entity:r}),_e(this,pe,{title:r?r.technicalName:"Not found"})}catch(r){e===this.request&&(this.failure=r instanceof Error?r.message:String(r))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,r){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,V(this,r)}}>${e}</button>`}link(e,r,i=""){return a`<a class=${i} href=${N(e)}
      @click=${s=>L(this,s,e)}>${r}</a>`}renderHeader(e,r){let i=Zn(e,r);return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}>
        ${i?a`<erpl-pill slot="pill" kind=${i.kind}>${i.label}</erpl-pill>`:d}
        ${this.readOnly?d:a`<div slot="actions" class="actions">
          ${this.link({name:"curate",id:e.id},"Curate","primary")}
          <div class="more" @keydown=${this.closeMenu}>
            <button aria-label="More actions" aria-haspopup="menu" aria-expanded=${String(this.menuOpen)}
              @click=${()=>this.menuOpen=!this.menuOpen}>…</button>
            ${this.menuOpen?a`<div role="menu">
                  ${this.menuItem("Export",{name:"feed",entity:e.id})}
                  ${this.menuItem("Relationships",{name:"relate",id:e.id})}
                </div>`:d}
          </div>
        </div>`}
      </erpl-page-header>
      <div class="subtitle mono">${Yn(e,r)}</div>
    </header>`}renderContext(e){let r=er(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${r.length?a`<erpl-kv-table .entries=${r}></erpl-kv-table>`:a`<p class="muted">Not curated yet${this.readOnly?d:a` · ${this.link({name:"curate",id:e.id},"Add business context")}`}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return d;let r=e.fields.some(c=>c.role),i=e.fields.some(c=>c.dataType),s=e.fields.some(c=>c.description),o=(...c)=>c.filter(([m])=>m).map(([,m])=>m),l=e.fields.map(c=>{let m=nr(c);return{id:c.name,cells:o([!0,a`<span class="mono">${c.name}</span>${c.isKey?a` <span class="meta">key</span>`:d}`],[r,c.role?.replace(/_/g," ")??""],[i,a`<span class="mono">${tr(c)}</span>`],[s,c.description??""]),detail:m.length?a`<erpl-kv-table .entries=${m}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${wt(e.id,a`<erpl-divided-table
          .header=${o([!0,"Name"],[r,"Role"],[i,"Type"],[s,"Description"])}
          .columns=${o([!0,3],[r,2],[i,2],[s,4])} .rows=${l}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.entity;if(e===void 0)return a`<p class="note">Loading…</p>`;if(e===null)return a`<div class="note">
        <p>This entity is not in the catalog.</p>
        <p>It may not have been synced, or the link is from another catalog.</p>
        <slot name="missing"></slot>
      </div>`;let r=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(e,r)} ${this.renderContext(e)}
      ${e.bw?a`<erpl-bw-section .entity=${e} .transport=${this.transport}></erpl-bw-section>`:d}
      ${this.renderFields(e)}
    </div>`}};K.styles=[T,k`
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
    `],p([v({attribute:"entity-id"})],K.prototype,"entityId",2),p([O({context:E,subscribe:!0}),v({attribute:!1})],K.prototype,"transport",2),p([v({attribute:"read-only",type:Boolean})],K.prototype,"readOnly",2),p([v({attribute:!1})],K.prototype,"now",2),p([b()],K.prototype,"entity",2),p([b()],K.prototype,"failure",2),p([b()],K.prototype,"menuOpen",2),K=p([_("erpl-entity-page")],K);var me=class{constructor(n,e){this.host=n;this.panels=e;this.stop=[];n.addController(this)}hostConnected(){let n=()=>this.host.requestUpdate();if(window.addEventListener("resize",n),this.stop=[...this.panels.map(e=>e.subscribe(n)),()=>window.removeEventListener("resize",n)],typeof ResizeObserver<"u"){let e=new ResizeObserver(n);e.observe(this.host),this.stop.push(()=>e.disconnect())}}hostDisconnected(){for(let n of this.stop)n();this.stop=[]}};var ir="http://www.w3.org/2000/svg",rr="http://www.w3.org/1999/xlink",Xi=new Set(["svg","g","defs","desc","title","rect","circle","ellipse","line","polyline","polygon","path","text","tspan","marker","linearGradient","radialGradient","stop","clipPath","pattern","mask"]);function es(t){return!/url\s*\((?!\s*["']?\s*#)/i.test(t)}function ts(t){let n=t.localName.toLowerCase(),e=t.value;return t.name.toLowerCase().startsWith("on")||n.startsWith("on")||t.name==="xmlns"||t.name.startsWith("xmlns:")||t.name.startsWith("xml:")?!1:n==="href"||n.endsWith(":href")||n==="src"?e.trim().startsWith("#"):n==="style"&&(e.includes("\\")||e.includes("@"))?!1:es(e)}function sr(t){let n=document.createElementNS(ir,t.localName);for(let e of t.attributes)ts(e)&&(e.namespaceURI===rr?n.setAttributeNS(rr,e.name,e.value):e.name.includes(":")||n.setAttribute(e.name,e.value));for(let e of t.childNodes)e.nodeType===Node.TEXT_NODE?n.append(e.textContent??""):e.nodeType===Node.ELEMENT_NODE&&or(e)&&n.append(sr(e));return n}var or=t=>(t.namespaceURI===ir||t.namespaceURI===null)&&Xi.has(t.localName);function ar(t){let n=new DOMParser().parseFromString(t,"image/svg+xml"),e=n.documentElement;return!e||e.localName!=="svg"||!or(e)||n.getElementsByTagName("parsererror").length?null:sr(e)}var ns="erpl-graph-state",lr="(prefers-color-scheme: dark)",rs=.6,is=1.25,_t=1.25;function ss(){let t=document.documentElement.dataset.theme;return t==="light"||t==="dark"?t:window.matchMedia?.(lr).matches?"dark":"light"}var U=class extends w{constructor(){super();this.entityId="";this.direction="both";this.depth=3;this.thumbnail=!1;this.resizable=!1;this.unavailable="";this.zoom=null;this.natural=0;this.naturalHeight=0;this.centred="";this.tall=0;this.height=new re({name:"height.lineage",min:200,max:()=>window.innerHeight*3});this.request=0;this.onScheme=()=>void this.load();new me(this,[this.height])}connectedCallback(){super.connectedCallback(),this.scheme=window.matchMedia?.(lr),this.scheme?.addEventListener("change",this.onScheme)}disconnectedCallback(){this.scheme?.removeEventListener("change",this.onScheme),this.resize?.disconnect(),this.resize=void 0,super.disconnectedCallback()}willUpdate(e){["entityId","direction","depth","transport"].some(r=>e.has(r))&&(this.picture=void 0,this.unavailable="",this.zoom=null,this.load())}updated(){let e=this.resizable?this.height.size:void 0;this.toggleAttribute("data-sized",e!==void 0),e!==void 0&&this.style.setProperty("--graph-height",`${e}px`),this.size(),this.resizable&&(this.tall=this.renderRoot.querySelector(".canvas")?.offsetHeight??0);let r=this.unavailable?"none":this.picture?this.picture.diagram.edges.length?"ready":"empty":"loading";this.dataset.state!==r&&(this.dataset.state=r,this.dispatchEvent(new CustomEvent(ns,{detail:r})))}size(){let e=this.renderRoot.querySelector(".canvas"),r=this.picture?.svg;if(!e||!r||this.thumbnail||!this.natural)return;!this.resize&&typeof ResizeObserver<"u"&&(this.resize=new ResizeObserver(()=>this.zoom===null&&this.size()),this.resize.observe(this));let i=e.clientWidth,s=this.scale(e);r.style.width=`${Math.round(this.natural*s)}px`;let o=this.zoom===null?`${i}x${this.highest(e)}`:this.centred;i&&(this.shown!==this.picture||this.centred!==o)&&(this.shown=this.picture,this.centred=o,this.centre(e))}highest(e){return(this.resizable?this.height.size:void 0)??(Number.parseFloat(getComputedStyle(e).maxHeight)||0)}scale(e){if(this.zoom!==null)return this.zoom;let r=e?.clientWidth??0;if(!r)return 1;let i=this.highest(e),s=this.resizable?window.innerHeight-e.getBoundingClientRect().top:0;s>this.height.min&&(i=Math.min(i||s,s));let o=i&&this.naturalHeight?i/this.naturalHeight:1/0;return Math.min(is,Math.max(rs,Math.min(r/this.natural,o)))}centre(e){let r=e.querySelector("rect.current");if(!r)return;let i=r.getBoundingClientRect(),s=e.getBoundingClientRect();i.left>=s.left&&i.right<=s.right&&i.top>=s.top&&i.bottom<=s.bottom||(e.scrollLeft+=i.left+i.width/2-(s.left+s.width/2),e.scrollTop+=i.top+i.height/2-(s.top+s.height/2))}zoomBy(e){let r=this.renderRoot.querySelector(".canvas"),i=this.scale(r)*e;this.zoom=Math.min(4,Math.max(.2,Math.round(i*100)/100))}fit(){this.zoom=null,this.centred=""}async load(){let e=++this.request,{transport:r,entityId:i,direction:s,depth:o}=this;if(!(!r||!i))try{let l=await r.lineageDiagram(i,{direction:s,maxDepth:o,variant:ss()});if(e!==this.request)return;let c=l.renderer!=="none"&&l.svg?ar(l.svg):null;if(!c){this.picture=void 0,this.unavailable=l.reason??"the server sent no picture";return}this.unavailable="",this.picture={diagram:l,svg:this.prepare(c,l)}}catch(l){if(e!==this.request)return;this.picture=void 0,this.unavailable=l instanceof Error?l.message:String(l)}}prepare(e,r){this.natural=Number.parseFloat(e.getAttribute("width")??"")||0,this.naturalHeight=Number.parseFloat(e.getAttribute("height")??"")||0,e.removeAttribute("height"),e.setAttribute("width","100%"),e.setAttribute("role","group"),e.setAttribute("aria-label",e.getAttribute("data-summary")??"Lineage diagram");let i=new Map(r.nodes.map(s=>[s.id,s]));for(let s of e.querySelectorAll("rect[data-node]")){let o=i.get(s.getAttribute("data-node"));if(!o||(o.id===this.entityId&&(s.classList.add("current"),s.setAttribute("aria-current","true")),this.thumbnail))continue;s.setAttribute("tabindex","0"),s.setAttribute("role","link");let l=o.displayName===o.technicalName?"":o.displayName;s.setAttribute("aria-label",[o.technicalName,o.objectType,l].filter(Boolean).join(", "))}return e}open(e){let i=e.target.closest("rect[data-node]")?.getAttribute("data-node");this.thumbnail||!i||!this.picture?.diagram.nodes.some(s=>s.id===i)||(e.preventDefault(),V(this,{name:"entity",id:i}))}onKey(e){e.key==="Enter"||e.key===" "?this.open(e):e.key==="+"||e.key==="="?this.zoomBy(_t):e.key==="-"?this.zoomBy(1/_t):e.key==="0"&&this.fit()}render(){if(this.unavailable)return this.thumbnail?d:a`<p class="meta note">No graph: ${this.unavailable}</p><slot name="fallback"></slot>`;let e=this.picture;if(!e)return this.transport&&this.entityId?a`<p class="meta">Loading…</p>`:d;let{diagram:r,svg:i}=e;if(this.thumbnail){let s={name:"relate",id:this.entityId,lens:"lineage",view:"graph"};return a`<a href=${N(s)} aria-label="Open the lineage graph"
        @click=${o=>L(this,o,s)}><div class="canvas">${i}</div>
        ${r.truncated?a`<span class="meta">Cut off: open the full graph</span>`:d}</a>`}return a`<div class="tools" role="group" aria-label="Zoom">
        <button type="button" aria-label="Zoom out" title="Zoom out (-)" @click=${()=>this.zoomBy(1/_t)}>−</button>
        <button type="button" aria-label="Zoom in" title="Zoom in (+)" @click=${()=>this.zoomBy(_t)}>+</button>
        <button type="button" aria-label="Fit to view" title="Fit to view (0)" @click=${()=>this.fit()}>Fit</button>
      </div>
      <div class="canvas" tabindex="0" aria-label="Lineage graph; plus, minus and 0 zoom"
        @click=${this.open} @keydown=${this.onKey}>${i}</div>
      ${this.resizable?a`<erpl-splitter pane="above" label="Resize lineage graph height" .panel=${this.height}
            .now=${this.tall} .limit=${this.height.max}></erpl-splitter>`:d}
      ${r.edges.length?d:a`<p class="meta note">No data flow is recorded for this entity.</p>`}
      ${r.truncated?a`<p class="meta note">Not everything is shown: the lineage goes on beyond this graph.</p>`:d}`}};U.styles=[T,k`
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
    `],p([v({attribute:"entity-id"})],U.prototype,"entityId",2),p([v()],U.prototype,"direction",2),p([v({type:Number})],U.prototype,"depth",2),p([v({type:Boolean,reflect:!0})],U.prototype,"thumbnail",2),p([v({type:Boolean,reflect:!0})],U.prototype,"resizable",2),p([O({context:E,subscribe:!0}),v({attribute:!1})],U.prototype,"transport",2),p([b()],U.prototype,"picture",2),p([b()],U.prototype,"unavailable",2),p([b()],U.prototype,"zoom",2),p([b()],U.prototype,"tall",2),U=p([_("erpl-lineage-graph")],U);var os=new Set(["hcpr_input","lineage","field_mapping","xref","elem-provider"]);function cr(t){return os.has(t.kind)||t.kind==="uses"&&t.fromObjectType!=="FUGR/FF"}function Tt(t,n,e){let r=t==="depends-on";return[...n.filter(i=>cr(i)!==r).map(i=>({edge:i,side:"to"})),...e.filter(i=>cr(i)===r).map(i=>({edge:i,side:"from"}))]}var en=[{code:"ADSO",meaning:"DataStore object (advanced): a BW table that stores data."},{code:"HCPR",meaning:"CompositeProvider: a view that unions or joins other providers."},{code:"MPRO",meaning:"MultiProvider: the older form of a CompositeProvider."},{code:"CUBE",meaning:"InfoCube: an older, star-schema data store."},{code:"IOBJ",meaning:"InfoObject: a characteristic or key figure that fields are built from."},{code:"IOBJ CHA",meaning:"Characteristic: what data is broken down by, e.g. customer."},{code:"IOBJ KYF",meaning:"Key figure: what is measured, e.g. revenue."},{code:"ELEM",meaning:"Query element: a query or one of its reusable parts."},{code:"REP",meaning:"Query (report) on a provider."},{code:"RKF",meaning:"Restricted key figure: a key figure limited to some values."},{code:"CKF",meaning:"Calculated key figure: a key figure computed by a formula."},{code:"RSDS",meaning:"DataSource: data as it arrives from a source system."},{code:"TRFN",meaning:"Transformation: the field mapping and rules of a load."},{code:"DTPA",meaning:"Data transfer process: the job that moves data from a source to a target."}];function ze(t,n){return t==="ELEM"&&n?n:t==="IOBJ"&&n?`IOBJ ${n}`:t}var pr=t=>en.find(n=>n.code===t)?.meaning??"";function as(t){let n=t.replace(/^(DTP|TR)_/,"");return n.length>=24&&/^[0-9A-Z]+$/.test(n)&&/\d/.test(n)}function Ue(t,n){let e=!!n&&n!==t;return e&&as(t)?{title:n,detail:t,mono:!1}:{title:t,detail:e?n:"",mono:!0}}var ls=500,dr=new WeakMap;function ur(t,n){let e=dr.get(t);e||dr.set(t,e=new Map);let r=e.get(n);return r||(r=(async()=>{let i=new Map,s;do{let o=await t.search("",{objectType:n,maxResults:ls,cursor:s});for(let{entity:l}of o.hits)l.objectSubtype&&i.set(l.id,l.objectSubtype);s=o.hasMore?o.nextCursor??void 0:void 0}while(s!==void 0);return i})().catch(()=>new Map),e.set(n,r)),r}var cs=["ELEM","IOBJ"];function ds(t,n){return n==="from"?{id:t.fromId,name:t.fromTechnicalName,title:t.fromDisplayName,objectType:t.fromObjectType??"",subtype:t.fromSubtype}:{id:t.toId,name:t.toTechnicalName,title:t.toDisplayName,objectType:t.toObjectType??"",subtype:t.toSubtype}}function Ae(t){let n=new Map;for(let{edge:e,side:r}of t){let i=ds(e,r),s=e.resolution==="resolved"?"":e.resolution,o=s!==""||i.name===null,l=n.get(i.id);l?(l.kinds=[...new Set([...l.kinds,...e.kinds])],o||Object.assign(l,{unsure:o,resolution:s})):n.set(i.id,{...i,kinds:[...new Set(e.kinds)],unsure:o,resolution:s,edge:e,side:r})}return[...n.values()]}var Re=(t,n)=>ze(t.objectType,t.subtype??n.get(t.id)),St=t=>[...new Set(t.kinds.map(Pn))].join(", "),tn=t=>t.resolution?`${St(t)} · ${t.resolution}`:St(t),he=t=>t.name===null?t.id:Ue(t.name,t.title).title,mr=(t,n)=>t<n?-1:t>n?1:0;function it(t,n){return[...t].sort((e,r)=>mr(Re(e,n),Re(r,n))||mr(he(e),he(r)))}function Rt(t,n,e){let r=[he(t),t.name,t.title,Re(t,n),tn(t)].join(" ").toLowerCase();return e.toLowerCase().split(/\s+/).every(i=>r.includes(i))}async function At(t,n){let e=cs.filter(i=>n.some(s=>s.objectType===i&&!s.subtype&&s.name!==null)),r=await Promise.all(e.map(i=>ur(t,i)));return new Map(r.flatMap(i=>[...i]))}var Fe=class extends w{constructor(){super(...arguments);this.code=""}updated(){this.title=pr(this.code)}render(){return a`${this.code}`}};Fe.styles=[T,k`
      :host { display: inline-block; flex: none; padding: 0 5px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-xs); font-size: 10px; font-weight: 600; line-height: 1.6;
        letter-spacing: 0.02em; color: var(--ink-muted); white-space: nowrap; vertical-align: 1px; }
      :host([code='']) { display: none; }
    `],p([v()],Fe.prototype,"code",2),Fe=p([_("erpl-type-badge")],Fe);function hr(t){return[{label:"System",value:g(t.system_sid)},{label:t.domain==="BW"?"InfoArea":"Package",value:g(t.package_or_infoarea)},{label:"Changed by",value:g(t.changed_by)},{label:"Changed at",value:ne(g(t.changed_at))},{label:"Extracted",value:ne(g(t.extracted_at))}].filter(n=>!!n.value)}async function nn(t){let n=await t(),e=[...n.edges];for(;n.nextCursor!==null;)n=await t(n.nextCursor),e.push(...n.edges);return e}function gr(t,n){return it(t,n).map(e=>fr(e,St(e),n))}function fr(t,n,e){let r=t.name===null?"Not in the catalog":Ue(t.name,t.title).detail||void 0;return{id:t.name===null?null:t.id,name:he(t),what:n,code:Re(t,e),title:r,unsure:t.name===null}}function vr(t,n){let e=new Map,r=new Map;for(let i of t){let s=i.depth??1;i.toId!==n&&(!r.has(i.toId)||s<e.get(i.toId))&&(r.set(i.toId,i),e.set(i.toId,s))}return{rows:Ae([...r.values()].map(i=>({edge:i,side:"to"}))),hops:e}}function br({rows:t,hops:n},e){return it(t,e).map(r=>{let i=n.get(r.id);return fr(r,`${i} ${i===1?"hop":"hops"}`,e)})}var yr=500,xr=3,ps=2,wr=20,us=8,F=class extends w{constructor(){super(...arguments);this.entityId="";this.noLineage=!1;this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.pictured=!1;this.subtypes=new Map;this.filters={};this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1,this.pictured=!1,this.filters={},this.subtypes=new Map;let{transport:r,entityId:i}=this;if(!r||!i)return;let s=async(m,y)=>{try{let f=await y();e===this.request&&(this.loaded={...this.loaded,[m]:f})}catch(f){let h=f instanceof Error?f.message:String(f);e===this.request&&(this.failures={...this.failures,[m]:h})}};s("provenance",async()=>hr(await r.callTool("catalog_get",{id:i,sections:["all"]})));let o=Promise.all([nn(m=>r.edgesFrom(i,{maxResults:yr,cursor:m})),nn(m=>r.whereUsed(i,{maxResults:yr,cursor:m}))]),l=async m=>{let y=await At(r,m);e===this.request&&y.size&&(this.subtypes=new Map([...this.subtypes,...y]))},c=async m=>{let y=Ae(Tt(m,...await o));return l(y),y};s("depends-on",()=>c("depends-on")),s("used-by",()=>c("used-by")),s("downstream",async()=>{let m=await r.lineage(i,{maxDepth:xr});e===this.request&&(this.truncated=m.truncated);let y=vr(m.chain,i);return l(y.rows),y}),s("drivers",async()=>(await r.driverTree(i)).filter(m=>m.formula).map(m=>({id:null,name:m.name,what:m.formula,mono:!0})))}renderRow(e){let r=e.id===null?null:{name:"entity",id:e.id},i=r?a`<a class="name mono" href=${N(r)}
          @click=${s=>L(this,s,r)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"} ${e.unsure?"unsure":""}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line"><span class="who">${i} ${e.code?a`<erpl-type-badge code=${e.code}></erpl-type-badge>`:d}</span><span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:d}
    </li>`}renderList(e,r){if(!r.length)return a`<p class="muted">None</p>`;let i=this.expanded.has(e)||r.length<=wr;return a`<ul>${(i?r:r.slice(0,wr)).map(s=>this.renderRow(s))}</ul>
      ${i?d:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${r.length}</button>`}`}renderRelated(e,r,i,s){let o=this.filters[e]??"",l=o?i.filter(c=>Rt(c,this.subtypes,o)):i;return a`${i.length>us?a`<input type="search" aria-label="Filter ${r}" placeholder="Filter ${i.length} by name or type"
            .value=${o} @input=${c=>this.filters={...this.filters,[e]:c.target.value}} />`:d}
      ${i.length&&!l.length?a`<p class="muted">No match</p>`:this.renderList(e,s(l))}`}renderSection(e,r,i,s){let o=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${r}></erpl-section-label>
      ${o!==void 0?a`<p class="error" role="alert">Could not load: ${o}</p>`:i===void 0?a`<p class="muted">Loading…</p>`:s(i)}
    </section>`}renderEdges(e,r){return this.renderSection(e,r,this.loaded[e],i=>this.renderRelated(e,r,i,s=>gr(s,this.subtypes)))}renderDownstream(){let e=this.loaded["used-by"]?.length??0;return this.renderSection("downstream","Downstream",this.loaded.downstream,r=>a`${this.renderRelated("downstream","Downstream",r.rows,i=>br({rows:i,hops:r.hops},this.subtypes))}
      ${this.truncated?a`<p class="meta">The data flow continues beyond ${xr} hops.</p>`:d}
      ${!r.rows.length&&e?a`<p class="meta pointer">No data flows on from here; see Used by (${e}) above.</p>`:d}`)}render(){if(!this.entityId||!this.transport)return d;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,r=>a`<erpl-kv-table .entries=${r}></erpl-kv-table>`)}
      ${this.noLineage?d:a`<section data-section="lineage" ?hidden=${!this.pictured}>
            ${this.pictured?a`<erpl-section-label text="Lineage"></erpl-section-label>`:d}
            <erpl-lineage-graph thumbnail entity-id=${this.entityId} direction="both" depth=${ps}
              .transport=${this.transport}
              @erpl-graph-state=${r=>this.pictured=r.detail==="ready"}
            ></erpl-lineage-graph>
          </section>`}
      ${this.renderEdges("depends-on","Depends on")} ${this.renderEdges("used-by","Used by")}
      ${this.renderDownstream()}
      ${e?this.renderSection("drivers","Drivers",this.loaded.drivers,r=>this.renderList("drivers",r)):d}`}};F.styles=[T,k`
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
    `],p([v({attribute:"entity-id"})],F.prototype,"entityId",2),p([v({type:Boolean,attribute:"no-lineage"})],F.prototype,"noLineage",2),p([O({context:E,subscribe:!0}),v({attribute:!1})],F.prototype,"transport",2),p([b()],F.prototype,"loaded",2),p([b()],F.prototype,"failures",2),p([b()],F.prototype,"expanded",2),p([b()],F.prototype,"truncated",2),p([b()],F.prototype,"pictured",2),p([b()],F.prototype,"subtypes",2),p([b()],F.prototype,"filters",2),F=p([_("erpl-entity-rail")],F);var $r={infoarea:["InfoArea","InfoAreas"],package:["Package","Packages"]};function ge(t){if(!t)return"";let n=new Map;for(let e of t.split(",")){let[r,i]=e.split(/:(.*)/s);if(!i||!$r[r])return t;n.set(r,[...n.get(r)??[],i])}return[...n].map(([e,r])=>`${$r[e][r.length>1?1:0]} ${r.join(", ")}`).join(" · ")}var ms=100,hs=50,gs=150,fs=30,kr=new Set(["ELEM","IOBJ"]),Cr=new WeakMap,D=class extends w{constructor(){super(...arguments);this.selectedId="";this.domain="";this.query="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.only=null;this.chips=[];this.scope="";this.error="";this.searches=0;this.revealed=""}willUpdate(e){if(e.has("transport")){let r=this.transport&&Cr.get(this.transport);this.types=void 0,this.listings=r?.listings??new Map,this.toggled=r?.toggled??new Set,this.text=r?.text??"",this.only=r?.only??null,this.hits=null,this.chips=[],this.revealed="",this.loadTree()}e.has("query")&&this.query&&(this.text=this.query.trim()),(e.has("transport")||e.has("domain")||e.has("query"))&&this.text&&this.runSearch()}updated(){if(this.transport){let{text:r,only:i,toggled:s,listings:o}=this;Cr.set(this.transport,{text:r,only:i,toggled:s,listings:o})}let{reveal:e}=this;e&&e.id===this.selectedId&&this.revealed!==e.id&&this.types&&!this.text&&(this.revealed=e.id,this.open(e))}async open({id:e,domain:r,objectType:i,objectSubtype:s}){let o=`${r}/${i}`,l=s?`${o}/${s}`:o,c={domain:r,objectType:i,...s&&{objectSubtype:s}},m=new Set(this.toggled).add(o).add(l);m.delete(r),this.toggled=m;for(let y=0;y<fs;y++){let f=this.listings.get(l);if(f?.entities.some(h=>h.id===e)||f?.nextCursor===null||(await this.loadRows(l,c),this.listings.get(l)===f))break}await this.updateComplete,this.renderRoot.querySelector('[aria-current="page"]')?.scrollIntoView?.({block:"nearest"})}disconnectedCallback(){super.disconnectedCallback(),clearTimeout(this.timer),this.timer=void 0}async attempt(e){this.error="";try{await e()}catch(r){this.error=r instanceof Error?r.message:String(r)}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[r,i]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=r,this.subtypes=i)})}loadRows(e,r){let i=this.transport;if(i)return this.attempt(async()=>{let s=this.listings.get(e),o=await i.search("",{...r,maxResults:ms,cursor:s?.nextCursor??void 0});i!==this.transport||this.listings.get(e)!==s||(this.listings=new Map(this.listings).set(e,{entities:[...s?.entities??[],...o.hits.map(l=>l.entity)],nextCursor:o.hasMore?o.nextCursor:null}))})}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let r=++this.searches,i=this.transport,s=this.text,o=e?this.hits:null;if(!s||!i){this.hits=null,this.only=null,this.chips=[],this.error="";return}e||this.loadChips(r,i,s),await this.attempt(async()=>{let l=await i.search(s,{domain:this.domain||void 0,objectType:this.only?.objectType,objectSubtype:this.only?.objectSubtype,maxResults:hs,cursor:o?.nextCursor??void 0});r===this.searches&&(!l.hits.length&&!o&&this.loadScope(i),this.hits={similar:l.hits.length>0&&l.hits.every(c=>c.similar)&&(o?.similar??!0),entities:[...o?.entities??[],...l.hits.map(c=>c.entity)],nextCursor:l.hasMore?l.nextCursor:null})})}async loadChips(e,r,i){try{let[s,o]=await Promise.all([r.objectTypes(i),r.objectSubtypes(i)]);if(e!==this.searches)return;let l=y=>y.filter(f=>!this.domain||f.domain===this.domain),c=new Map,m=(y,f,h)=>{let x=ze(y,h),C=c.get(x)??{objectType:y,objectSubtype:h,count:0};c.set(x,{...C,count:C.count+f})};for(let y of l(o))kr.has(y.objectType)&&m(y.objectType,y.count,y.objectSubtype);for(let y of l(s))kr.has(y.objectType)||m(y.objectType,y.count);this.chips=[...c.values()]}catch{e===this.searches&&(this.chips=[])}}async loadScope(e){try{this.scope=ge((await e.stats()).cacheSyncedScope)}catch{this.scope=""}}narrow(e){this.only=e,this.runSearch()}onInput(){this.text=this.input.value.trim(),this.only=null,clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),gs)}toggle(e,r){let i=new Set(this.toggled);i.delete(e)||i.add(e),this.toggled=i,r&&i.has(e)&&!this.listings.has(e)&&r()}onKeyDown(e){let r=[...this.renderRoot.querySelectorAll("[data-item]")],i=e.composedPath()[0],s=r.indexOf(i),{key:o}=e;if(o==="ArrowDown")r[Math.min(s+1,r.length-1)]?.focus();else if(o==="ArrowUp"&&s>=0)(r[s-1]??this.input).focus();else if(o==="Enter"&&i===this.input)this.timer!==void 0?this.runSearch():this.hits?.entities[0]&&V(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&i.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&i.getAttribute("aria-expanded")==="true")i.click();else return;e.preventDefault()}renderRow(e,r,i=!1){let s={name:"entity",id:e.id},{title:o,detail:l,mono:c}=Ue(e.technicalName,e.displayName);return a`<a
      class="item row level-${r}"
      data-item
      href=${N(s)}
      aria-current=${e.id===this.selectedId?"page":d}
      @click=${m=>L(this,m,s)}
    >
      <span class="line">
        <span class="label ${c?"mono":""}">${o}</span>
        ${i?a`<erpl-type-badge code=${ze(e.objectType,e.objectSubtype)}></erpl-type-badge>`:d}
        ${e.isCurated?a`<span class="curated" title="Curated: has business context">Curated</span>`:d}
      </span>
      ${l?a`<span class="meta" title=${l}>${l}</span>`:d}
    </a>`}renderMore(e,r){return a`<button class="item more level-${e}" data-item @click=${r}>Show more</button>`}renderNode(e,r,i,s,o,l){return a`<button
      class="item node level-${s}"
      data-item
      aria-expanded=${String(o)}
      @click=${()=>this.toggle(e,l)}
    >
      <span class="name">${r}</span><span class="meta">${i}</span>
    </button>`}renderListing(e,r,i,s){let o=this.listings.get(e);if(!o)return d;let l=s?o.entities.filter(s):o.entities;return a`${l.map(c=>this.renderRow(c,i))}
    ${o.nextCursor!==null?this.renderMore(i,()=>this.loadRows(e,r)):d}`}renderType({domain:e,objectType:r,count:i}){let s=`${e}/${r}`,o=this.toggled.has(s),l={domain:e,objectType:r},c=this.subtypes.filter(f=>f.domain===e&&f.objectType===r),m=i>c.reduce((f,h)=>f+h.count,0),y=m?()=>this.loadRows(s,l):void 0;return a`${this.renderNode(s,r,i,1,o,y)}
    ${o?a`${c.map(f=>{let h=`${s}/${f.objectSubtype}`,x={...l,objectSubtype:f.objectSubtype},C=this.toggled.has(h);return a`${this.renderNode(h,f.objectSubtype,f.count,2,C,()=>this.loadRows(h,x))}
          ${C?this.renderListing(h,x,3):d}`})}
        ${m?this.renderListing(s,l,2,f=>!f.objectSubtype):d}`:d}`}renderTree(){if(!this.types)return d;let e=this.types.filter(r=>!this.domain||r.domain===this.domain);return e.length?[...new Set(e.map(r=>r.domain))].map(r=>{let i=e.filter(l=>l.domain===r),s=!this.toggled.has(r),o=i.reduce((l,c)=>l+c.count,0);return a`${this.renderNode(r,r,o,0,s)}
      ${s?i.map(l=>this.renderType(l)):d}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderChips(){if(this.chips.length<2&&!this.only)return d;let e=(r,i)=>r?.objectType===i.objectType&&r?.objectSubtype===i.objectSubtype;return a`<div class="chips" role="group" aria-label="Narrow to a type">
      <button type="button" aria-pressed=${String(!this.only)} @click=${()=>this.narrow(null)}>All</button>
      ${this.chips.map(r=>a`<button type="button" aria-pressed=${String(e(this.only,r))}
          @click=${()=>this.narrow(r)}>${ze(r.objectType,r.objectSubtype)} ${r.count}</button>`)}
    </div>`}renderNoHits(){return a`<div class="note">
      <p>Nothing matches “${this.text}”.</p>
      <ul class="tips">
        <li>Search matches whole words of names and descriptions.</li>
        <li>Try the full technical name, fewer words, or another word.</li>
        <li>Or clear the box and browse the tree.</li>
      </ul>
      ${this.scope?a`<p>Only what was synced is here: ${this.scope}.</p>`:d}
    </div>`}renderHits(e){return a`${this.renderChips()}
    ${e.similar?a`<p class="note">No exact match for “${this.text}”. Similar names:</p>`:d}
    ${e.entities.length?e.entities.map(r=>this.renderRow(r,0,!0)):this.renderNoHits()}
    ${e.nextCursor!==null?this.renderMore(0,()=>this.runSearch(!0)):d}`}render(){return a`<div class="top">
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
          </div>`:d}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};D.styles=[T,k`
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
    `],p([v({attribute:"selected-id"})],D.prototype,"selectedId",2),p([v()],D.prototype,"domain",2),p([v()],D.prototype,"query",2),p([v({attribute:!1})],D.prototype,"reveal",2),p([O({context:E,subscribe:!0}),v({attribute:!1})],D.prototype,"transport",2),p([b()],D.prototype,"types",2),p([b()],D.prototype,"subtypes",2),p([b()],D.prototype,"toggled",2),p([b()],D.prototype,"listings",2),p([b()],D.prototype,"text",2),p([b()],D.prototype,"hits",2),p([b()],D.prototype,"only",2),p([b()],D.prototype,"chips",2),p([b()],D.prototype,"scope",2),p([b()],D.prototype,"error",2),p([En("input")],D.prototype,"input",2),D=p([_("erpl-catalog-explorer")],D);var Ee=class extends w{willUpdate(n){n.has("transport")&&this.load()}async load(){this.stats=void 0;try{this.stats=await this.transport?.stats()}catch{}}render(){let n=this.stats,e=ge(n?.cacheSyncedScope);return a`
      <p class="muted">Select an object to see its details.</p>
      <p>This catalog is a local, read-only copy of the metadata of your SAP system: what each object is,
        where its data comes from, what uses it, and the business context added here.</p>
      ${n?a`<p class="muted">${n.entityCount} objects${n.systemSid?` from ${n.systemSid}`:""}${e?` · synced: ${e}`:d}</p>`:d}
      <erpl-section-label text="Glossary"></erpl-section-label>
      <dl>
        ${en.map(r=>a`<dt><erpl-type-badge code=${r.code}></erpl-type-badge></dt><dd>${r.meaning}</dd>`)}
      </dl>`}};Ee.styles=[T,k`
      :host { max-width: 640px; padding: var(--space-page-padding); }
      p { margin-bottom: var(--space-sm); }
      erpl-section-label { margin: var(--space-lg) 0 var(--space-xs); }
      dl { display: grid; grid-template-columns: 80px minmax(0, 1fr); gap: var(--space-xs) var(--space-sm); margin: 0; }
      dd { margin: 0; color: var(--ink-muted); }
    `],p([O({context:E,subscribe:!0}),v({attribute:!1})],Ee.prototype,"transport",2),p([b()],Ee.prototype,"stats",2),Ee=p([_("erpl-catalog-start")],Ee);var vs=320,bs=1100,Z=class extends w{constructor(){super();this.selectedId="";this.domain="";this.browsing=!1;this.explorer=new re({name:"width.explorer",initial:276,min:200,max:()=>Math.min(560,this.room-(window.innerWidth>=bs?this.rail.min:0))});this.rail=new re({name:"width.rail",initial:300,min:220,max:()=>Math.min(window.innerWidth*.6,this.room-(this.explorer.collapsed?0:this.explorer.size))});new me(this,[this.explorer,this.rail]),this.addEventListener(xt,e=>this.shown=e.detail)}get room(){return(this.clientWidth||window.innerWidth)-vs-2}willUpdate(e){e.has("selectedId")&&(this.browsing=!1)}updated(){this.style.setProperty("--explorer-width",`${this.explorer.collapsed?0:this.explorer.size}px`),this.style.setProperty("--rail-width",`${this.rail.collapsed?0:this.rail.size}px`),this.toggleAttribute("data-explorer-collapsed",this.explorer.collapsed),this.toggleAttribute("data-rail-collapsed",this.rail.collapsed)}renderMissing(){let e={name:"discover"};return a`<a href=${N(e)} @click=${r=>L(this,r,e)}>Back to Discover</a>`}render(){let e=this.shown?.id===this.selectedId?this.shown.entity:void 0,r=e===null;return a`${this.selectedId?a`<button type="button" class="browse" aria-expanded=${String(this.browsing)}
            @click=${()=>this.browsing=!this.browsing}>${this.browsing?"Hide":"Browse"} catalog</button>`:d}
      <erpl-catalog-explorer
        class=${this.browsing?"open":""}
        selected-id=${this.selectedId}
        domain=${this.domain}
        .reveal=${e??void 0}
        .transport=${this.transport}
      ></erpl-catalog-explorer>
      <erpl-splitter label="Resize catalog explorer" collapsible="catalog explorer" .panel=${this.explorer}
        .now=${this.explorer.size} .limit=${this.explorer.max}></erpl-splitter>
      ${this.selectedId?a`<div class="detail ${r?"alone":""}">
            <main>
              <erpl-entity-page entity-id=${this.selectedId} .transport=${this.transport}>
                <div slot="missing">${this.renderMissing()}</div>
              </erpl-entity-page>
            </main>
            ${r?d:a`<erpl-splitter label="Resize details panel" pane="after" collapsible="details panel"
                  .panel=${this.rail} .now=${this.rail.size} .limit=${this.rail.max}></erpl-splitter><aside>
                  <erpl-entity-rail entity-id=${this.selectedId} .transport=${this.transport}></erpl-entity-rail>
                </aside>`}
          </div>`:a`<erpl-catalog-start class="home detail alone" .transport=${this.transport}></erpl-catalog-start>`}`}};Z.styles=[T,k`
      :host {
        display: grid;
        grid-template-columns: var(--explorer-width, 276px) 1px minmax(0, 1fr);
        grid-template-rows: minmax(0, 1fr);
        height: 100%;
        min-height: 0;
      }
      erpl-catalog-explorer { min-width: 0; min-height: 0; }
      .detail {
        display: grid;
        grid-template-columns: minmax(0, 1fr) 1px var(--rail-width, 300px);
        grid-template-rows: minmax(0, 1fr);
        min-width: 0;
        min-height: 0;
      }
      .detail.alone { grid-template-columns: minmax(0, 1fr); }
      main, aside { min-width: 0; min-height: 0; }
      /* The entity page scrolls and pads itself: one scroll bar, not two. */
      main { overflow: hidden; }
      aside { overflow: auto; padding: var(--space-page-padding); }
      .home { display: block; min-width: 0; overflow: auto; }
      .browse { display: none; }
      /* A folded panel is out of sight and out of the tab order. */
      @media (min-width: 900px) {
        :host([data-explorer-collapsed]) erpl-catalog-explorer { visibility: hidden; overflow: hidden; }
      }
      @media (min-width: 1100px) {
        :host([data-rail-collapsed]) aside { visibility: hidden; overflow: hidden; padding: 0; }
      }
      /* The rail moves under the page, and the two scroll as one. */
      @media (max-width: 1099px) {
        .detail { display: block; overflow: auto; }
        main, aside { overflow: visible; }
        erpl-entity-page { height: auto; overflow: visible; }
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
    `],p([v({attribute:"selected-id",reflect:!0})],Z.prototype,"selectedId",2),p([v()],Z.prototype,"domain",2),p([O({context:E,subscribe:!0}),v({attribute:!1})],Z.prototype,"transport",2),p([b()],Z.prototype,"shown",2),p([b()],Z.prototype,"browsing",2),Z=p([_("erpl-discover")],Z);var Tr=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"csv",title:"CSV",badge:"table",text:"One row per object, for a spreadsheet."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],Et=(t,n)=>t<n?-1:t>n?1:0;function Sr(t){let n=new Map;for(let e of t){let r=g(e.package_or_infoarea);if(!r)continue;let i=g(e.domain)??"",s=i==="BW",o=g(e.system_sid)??"",l=`${s?"infoarea":"package"} ${o} ${r}`,c=n.get(l)??{key:l,name:r,infoarea:s,sid:o,domains:[],count:0};c.domains.includes(i)||(c.domains=[...c.domains,i].sort(Et)),c.count+=1,n.set(l,c)}return[...n.values()].sort((e,r)=>Et(e.domains[0],r.domains[0])||Et(e.name,r.name)||Et(e.sid,r.sid))}function Rr(t){let n=t.next_cursor;return{hits:$(t.hits),next:t.has_more===!0&&typeof n=="number"?n:null}}var _r=t=>/^[\w./<>-]+$/.test(t)?t:`'${t.replaceAll("'","'\\''")}'`;function Ar(t,n,e){let r=t.infoarea?"--infoarea":"--package";return`erpl-adt catalog build --sid ${_r(n||"<SID>")} ${r} ${_r(t.name)} --format ${e}`}var ys=500,j=class extends w{constructor(){super(...arguments);this.entityId="";this.curation=!0;this.saving=!1;this.error="";this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let r=[],i;do{let o=Rr(await e.callTool("catalog_search",{query:"",max_results:ys,cursor:i}));r.push(...o.hits),i=o.next??void 0}while(i!==void 0&&e===this.transport);if(e!==this.transport)return;let s=Sr(r);await this.preselect(e,s),this.scopes=s}catch(r){e===this.transport&&(this.error=r instanceof Error?r.message:String(r))}}async preselect(e,r){if(this.entityId)try{let i=await e.getEntity(this.entityId),s=i&&r.find(o=>o.name===i.packageOrInfoarea&&o.infoarea===(i.domain==="BW"));s&&(this.selected=s.key)}catch{}}async download(e){let r=this.transport;if(!(!r||this.saving)){this.saving=!0,this.outcome=void 0;try{let i=await r.callTool("catalog_export",{scope:e.infoarea?{infoarea:e.name}:{package:e.name},format:this.format,include_curation:this.curation}),s=String(i.filename??`catalog-${e.name}.${this.format}`),o=URL.createObjectURL(new Blob([String(i.text??"")],{type:String(i.mime_type??"text/plain")})),l=document.createElement("a");l.href=o,l.download=s,l.click(),setTimeout(()=>URL.revokeObjectURL(o));let c=typeof i.entity_count=="number"?i.entity_count:void 0;this.outcome={ok:!0,text:`Saved ${s}${c===void 0?"":` with ${c} objects`}`}}catch(i){let s=i instanceof Error?i.message:String(i);this.outcome={ok:!1,text:/unknown tool|tool not found/i.test(s)?"This server cannot export the catalog itself; update erpl-adt, or use the command below.":`Export failed: ${s}`}}finally{this.saving=!1}}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,r){let i=new Set(e.map(s=>s.sid)).size>1;return a`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${e.map(s=>a`<label class="scope">
            <input
              type="radio"
              name="scope"
              .value=${s.key}
              .checked=${s.key===r.key}
              @change=${()=>{this.selected=s.key,this.copied="no",this.outcome=void 0}}
            />
            <span class="name mono">${s.name}</span>
            <span class="meta">${s.infoarea?"InfoArea":"Package"}</span>
            <span class="meta">${s.domains.join(", ")}</span>
            <span class="meta">${s.count} ${s.count===1?"object":"objects"}</span>
            ${i?a`<span class="meta mono">${s.sid}</span>`:d}
          </label>`)}
      </div>
    </section>`}renderFormats(){return a`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${Tr.map(e=>a`<label class="tile">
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
    </section>`}noTables(e){return this.format==="openmetadata"&&!e.domains.some(r=>r==="DDIC"||r==="CDS")}renderDownload(e){let r=this.noTables(e);return a`<section>
      <erpl-section-label text="Download"></erpl-section-label>
      <label class="curation">
        <input type="checkbox" .checked=${this.curation}
          @change=${i=>this.curation=i.target.checked} />
        Include business context (definitions, owners, confidentiality)
      </label>
      <div class="go">
        <button type="button" class="download primary" ?disabled=${r||this.saving}
          @click=${()=>void this.download(e)}>${this.saving?"Exporting…":"Download"}</button>
        ${this.outcome?a`<span role=${this.outcome.ok?"status":"alert"} class=${this.outcome.ok?"muted":"warn"}>
              ${this.outcome.text}</span>`:d}
      </div>
      ${r?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:d}
    </section>`}renderCommand(e){if(this.format==="csv")return d;let r=e.sid||this.typedSid,i=Ar(e,r,this.format);return a`<section>
      <erpl-section-label text="Reproduce from SAP"></erpl-section-label>
      ${e.sid?d:a`<div class="system">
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
        <button type="button" class="primary" ?disabled=${!r} @click=${()=>this.copy(i)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:d}
      <p class="note meta">
        This reads the system again and leaves out what was added here. Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let e=this.scopes,r=e?.find(i=>i.key===this.selected)??e?.[0];return a`
      <erpl-page-header title="Export" subtitle="Download what the catalog holds"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${e&&r?[this.renderScopes(e,r),this.renderFormats(),this.renderDownload(r),this.renderCommand(r)]:d}
      ${e&&!r?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:d}
      ${this.transport&&!e&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};j.styles=[T,oe,k`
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
    `],p([O({context:E,subscribe:!0}),v({attribute:!1})],j.prototype,"transport",2),p([v({attribute:"entity-id"})],j.prototype,"entityId",2),p([b()],j.prototype,"curation",2),p([b()],j.prototype,"saving",2),p([b()],j.prototype,"outcome",2),p([b()],j.prototype,"scopes",2),p([b()],j.prototype,"error",2),p([b()],j.prototype,"selected",2),p([b()],j.prototype,"format",2),p([b()],j.prototype,"typedSid",2),p([b()],j.prototype,"copied",2),j=p([_("erpl-feed-export")],j);var qe=(t,n,e=!1)=>n?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${t}</span>`:a`<span class=${e?"mono":""}>${t}</span>`,rn=t=>({rows:Ae(t),last:tn,lastHeader:"Relationship"});function Ot(t,n,e){let r=new Map;for(let i of t){let s=n==="from"?i.fromId:i.toId;r.set(s,Math.min(r.get(s)??1/0,i.depth??0))}return Ae(t.map(i=>({edge:i,side:n}))).map(i=>({row:i,hops:e(r.get(i.id))}))}function sn(t){let n=new Map(t.map(({row:e,hops:r})=>[e,r]));return{rows:[...n.keys()],last:e=>n.get(e),lastHeader:"Hops"}}var Er=t=>sn(Ot(t,"from",String)),Or=t=>sn(Ot(t,"to",String)),Pr=(t,n)=>sn([...Ot(t,"from",e=>`${e} up`),...Ot(n,"to",e=>`${e} down`)]);function Dr(t,n,e,r){let i=e?t.rows.filter(s=>Rt(s,n,e)):t.rows;return{header:["Name","Type","Description",t.lastHeader],columns:[3,1,4,2],rows:it(i,n).map(s=>{let o=s.name===null?"Not in the catalog":he(s)===s.name?s.title??"":s.name;return{id:`${s.side} ${s.id}`,cells:[qe(he(s),s.unsure,s.name!==null),qe(a`<erpl-type-badge code=${Re(s,n)}></erpl-type-badge>`,s.unsure),qe(o,s.unsure),qe(t.last(s),s.unsure)],...s.name===null?{}:{onClick:()=>r(s.id)}}})}}function Mr(t){return{header:["Field","Formula"],columns:[1,3],rows:t.map(n=>({id:n.name,cells:[qe(n.name,!1,!0),qe(n.formula,!1,!0)]}))}}var xs=8,on={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},upstream:{label:"Upstream",empty:"Nothing upstream of this entity"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},lineage:{label:"Lineage",empty:"No data flow is recorded for this entity"},drivers:{label:"Drivers",empty:"No calculated fields"}},an=t=>t.out!==null||t.in!==null,ws={graph:"Graph",table:"Table"},Nr=t=>t instanceof Error?t.message:String(t),M=class extends w{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.view="";this.direction="both";this.depth=5;this.failure="";this.moreFailure="";this.loadingMore=!1;this.subtypes=new Map;this.needle="";this.users=0;this.headerRequest=0;this.request=0}get current(){return le.includes(this.lens)?this.lens:"used-by"}get isFlow(){return this.current==="upstream"||this.current==="downstream"||this.current==="lineage"}get shownAs(){return this.view==="table"?"table":"graph"}willUpdate(e){let r=e.has("entityId")||e.has("transport");r&&this.loadEntity(),(r||["lens","direction","depth"].some(i=>e.has(i)))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let r=await this.transport.getEntity(this.entityId);if(e!==this.headerRequest)return;this.entity=r,r&&_e(this,pe,{title:r.technicalName})}catch{}}async fetch(e,r){let i=this.entityId;switch(r){case"used-by":case"depends-on":return{lens:r,...await this.page(e,r)};case"upstream":return{lens:r,lineage:await e.lineage(i,{maxDepth:this.depth,direction:"up"})};case"downstream":return{lens:r,lineage:await e.lineage(i,{maxDepth:this.depth})};case"lineage":{let s=c=>this.direction==="both"||this.direction===c?e.lineage(i,{maxDepth:this.depth,...c==="up"&&{direction:c}}):Promise.resolve(null),[o,l]=await Promise.all([s("up"),s("down")]);return{lens:r,up:o,down:l}}case"drivers":return{lens:r,fields:await e.driverTree(i)}}}async page(e,r,i){let s=this.entityId,o={edges:[],hasMore:!1,nextCursor:null},l=(y,f)=>f===null?Promise.resolve(o):y(f),c=i,m=[];do{let[y,f]=await Promise.all([l(h=>e.edgesFrom(s,h===void 0?{}:{cursor:h}),c?.out),l(h=>e.whereUsed(s,h===void 0?{}:{cursor:h}),c?.in)]);c={out:y.nextCursor,in:f.nextCursor},m=Tt(r,y.edges,f.edges)}while(!m.length&&an(c));return{neighbors:m,next:c}}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,this.needle="",this.users=0,!(!this.transport||!this.entityId))try{let r=await this.fetch(this.transport,this.current);if(e!==this.request)return;this.data=r,this.complete(this.transport,r,e)}catch(r){e===this.request&&(this.failure=Nr(r))}}listed(e){switch(e.lens){case"used-by":case"depends-on":return rn(e.neighbors);case"upstream":return Er(e.lineage.chain);case"downstream":return Or(e.lineage.chain);case"lineage":return Pr(e.up?.chain??[],e.down?.chain??[]);case"drivers":return null}}async complete(e,r,i){let s=await At(e,this.listed(r)?.rows??[]);if(i===this.request&&s.size&&(this.subtypes=new Map([...this.subtypes,...s])),!(r.lens!=="downstream"||r.lineage.chain.length))try{let{neighbors:o}=await this.page(e,"used-by");i===this.request&&(this.users=rn(o).rows.length)}catch{}}async loadMore(){let e=this.data;if(!this.transport||!e||!("neighbors"in e)||!an(e.next)||this.loadingMore)return;let r=this.request;this.loadingMore=!0,this.moreFailure="";try{let i=await this.page(this.transport,e.lens,e.next);if(r!==this.request)return;this.data={lens:e.lens,neighbors:[...e.neighbors,...i.neighbors],next:i.next},this.complete(this.transport,this.data,r)}catch(i){r===this.request&&(this.moreFailure=Nr(i))}r===this.request&&(this.loadingMore=!1)}show(e,r=this.view){this.lens=e,this.view=r,V(this,{name:"relate",id:this.entityId,lens:e,...r&&{view:r}})}async onViewKey(e){e.key!=="ArrowRight"&&e.key!=="ArrowLeft"||(e.preventDefault(),e.stopPropagation(),this.show(this.current,this.shownAs==="graph"?"table":"graph"),await this.updateComplete,this.renderRoot.querySelector('.views [aria-selected="true"]')?.focus())}async onTabKey(e){let r=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!r)return;e.preventDefault();let i=le[(le.indexOf(this.current)+r+le.length)%le.length];this.show(i),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return d;let r={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${N(r)} @click=${i=>L(this,i,r)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){if(e.lens==="drivers")return Mr(e.fields);let r=i=>V(this,{name:"entity",id:i});return Dr(this.listed(e),this.subtypes,this.needle,r)}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:d;let r=this.table(e),s=this.listed(e)?.rows.length??0;return a`
      ${s>xs?a`<input type="search" aria-label="Filter the list" placeholder="Filter ${s} by name or type"
            .value=${this.needle} @input=${o=>this.needle=o.target.value} />`:d}
      ${wt(e.lens,a`<erpl-divided-table .header=${r.header} .columns=${r.columns} .rows=${r.rows}
          empty-text=${this.needle?"No match":on[e.lens].empty}></erpl-divided-table>`)}
      ${this.users?a`<p class="after">No data flows on from here.
            <button type="button" class="link" @click=${()=>this.show("used-by")}>See Used by (${this.users})</button></p>`:d}
      ${(e.lens==="upstream"||e.lens==="downstream")&&e.lineage.truncated||e.lens==="lineage"&&(e.up?.truncated||e.down?.truncated)?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:d}
      ${"neighbors"in e&&an(e.next)?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:d}
          </div>`:d}
    `}renderViews(){return this.isFlow?a`<div class="views" role="tablist" aria-label="View" @keydown=${this.onViewKey}>
      ${Wt.map(e=>a`<button role="tab" aria-selected=${String(e===this.shownAs)}
          tabindex=${e===this.shownAs?"0":"-1"} @click=${()=>this.show(this.current,e)}>
          ${ws[e]}</button>`)}
    </div>`:d}renderPanel(){return!this.isFlow||this.shownAs==="table"?this.renderLens():a`<erpl-lineage-graph resizable entity-id=${this.entityId} depth=${this.depth}
      direction=${this.current==="downstream"?"down":this.current==="upstream"?"up":this.direction} .transport=${this.transport}>
      <div slot="fallback">${this.renderLens()}</div>
    </erpl-lineage-graph>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar">
        <div role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
          ${le.map(r=>a`<button role="tab" aria-selected=${String(r===e)}
              tabindex=${r===e?"0":"-1"} @click=${()=>this.show(r)}>${on[r].label}</button>`)}
        </div>
        ${this.renderViews()}
      </div>
      <div role="tabpanel" aria-label=${on[e].label}>${this.renderPanel()}</div>
    `}};M.styles=[T,k`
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
    `],p([v({attribute:"entity-id"})],M.prototype,"entityId",2),p([v()],M.prototype,"lens",2),p([v()],M.prototype,"view",2),p([v()],M.prototype,"direction",2),p([v({type:Number})],M.prototype,"depth",2),p([O({context:E,subscribe:!0}),v({attribute:!1})],M.prototype,"transport",2),p([b()],M.prototype,"entity",2),p([b()],M.prototype,"data",2),p([b()],M.prototype,"failure",2),p([b()],M.prototype,"moreFailure",2),p([b()],M.prototype,"loadingMore",2),p([b()],M.prototype,"subtypes",2),p([b()],M.prototype,"needle",2),p([b()],M.prototype,"users",2),M=p([_("erpl-relationships")],M);function $s(t){let n=Ce(t);return n?`${bt(n,new Date)} ${Xe(t)}`:t}function Lr(t,n){if(t==="ok"||t==="")return d;let e=t.charAt(0).toUpperCase()+t.slice(1);return a`<erpl-pill slot=${n??d} kind="warning">${e}</erpl-pill>`}var jr=t=>t.finishedAt||t.startedAt,fe=class extends w{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[r,i]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:r,runs:i})}catch(r){e===this.transport&&(this.error=r instanceof Error?r.message:String(r))}}renderStrip(e){let r=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${r.map(([i,s,o])=>a`<div class="stat">
          <div class="caps">${i.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${s}</div>
        </div>`)}
    </div>`}warningCount({warnings:e,warningCount:r}){return r?a`<span style="color:var(--warning-ink);font-weight:600">${r}
      ${r===1?"warning":"warnings"}</span>`:d}notes({warnings:e,warningCount:r,incompleteScopes:i}){let s=r-e.length;if(!(!e.length&&!i.length))return a`${e.map(o=>a`<div>${o.count>1?`${o.count} × `:""}${o.message}</div>`)}
    ${s>0?a`<div>${s} more not listed</div>`:d}
    ${i.length?a`<div>Not read completely: ${i.map(ge).join(" · ")}</div>`:d}`}renderRuns(e){let r=e.map(i=>({id:i.id,detail:this.notes(i),cells:[a`<span class="mono">${ne(jr(i))}</span>`,a`<span title=${i.scope}>${ge(i.scope)}</span>`,a`<span class="muted">${i.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${On(i)}</span>${Lr(i.status)}${this.warningCount(i)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[3,3,2,4]}
        .rows=${r}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${$s(jr(e))} · ${ge(e.scope)}`:""}>
        ${e?Lr(e.status,"pill"):d}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:d}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};fe.styles=[T,oe,k`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([O({context:E,subscribe:!0}),v({attribute:!1})],fe.prototype,"transport",2),p([b()],fe.prototype,"data",2),p([b()],fe.prototype,"error",2),fe=p([_("erpl-sync-status")],fe);var X=class extends w{constructor(){super();this.route={name:"discover"};this.sidebar=new re({name:"width.sidebar",initial:220,min:160,max:()=>Math.min(400,(this.clientWidth||window.innerWidth)-600)});new me(this,[this.sidebar]),this.addEventListener(Qt,e=>{e.stopPropagation();let{route:r}=e.detail;this.unsaved()&&!(r.name==="curate"&&this.route.name==="curate"&&r.id===this.route.id)?this.leaving=r:this.router?.navigate(r)}),this.addEventListener(pe,e=>this.name(e.detail.title))}unsaved(){return!!this.renderRoot?.querySelector("erpl-curate")?.dirty}name(e){document.title=e?`${e} · erpl-adt catalog`:"erpl-adt catalog"}show(e){let r=this.route;if(r.name==="curate"&&!(e.name==="curate"&&e.id===r.id)&&this.unsaved()){this.leaving=e,this.router?.navigate(r);return}this.route=e,e.name==="sync"?this.name("Sync status"):e.name==="feed"?this.name("Export"):e.name==="discover"&&this.name(e.domain??"")}discard(){let e=this.leaving;this.leaving=void 0,this.route=e,this.router?.navigate(e)}connectedCallback(){super.connectedCallback(),this.router=new ft,this.route=this.router.route,this.router.subscribe(e=>this.show(e)),this.show(this.route)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}updated(){this.style.setProperty("--sidebar-width",`${this.sidebar.size}px`)}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <erpl-splitter label="Resize navigation sidebar" .panel=${this.sidebar} .now=${this.sidebar.size}
        .limit=${this.sidebar.max}></erpl-splitter>
      <main class=${e?"flush":""}>${this.view(this.route)}</main>
      ${this.leaving?this.renderQuestion():d}`}renderQuestion(){let e=()=>this.leaving=void 0;return a`<div class="ask">
      <div role="alertdialog" aria-labelledby="ask-title" @keydown=${r=>r.key==="Escape"&&e()}>
        <strong id="ask-title">Discard unsaved changes?</strong>
        <p>Your edits to this entry are not saved.</p>
        <footer>
          <button type="button" autofocus @click=${e}>Keep editing</button>
          <button type="button" @click=${()=>this.discard()}>Discard changes</button>
        </footer>
      </div>
    </div>`}view(e){switch(e.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${e.name==="entity"?e.id:""}
          domain=${e.name==="discover"&&e.domain||d}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${e.id} lens=${e.lens??"used-by"}
          view=${e.view??""}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${e.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export entity-id=${e.entity??""}></erpl-feed-export>`}}};X.styles=[T,k`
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
      .ask { position: fixed; inset: 0; z-index: 10; display: grid; place-items: center;
        background: rgb(0 0 0 / 0.4); }
      .ask > div { max-width: 360px; padding: var(--space-lg); border: 1px solid var(--line-strong);
        border-radius: var(--radius-lg); background: var(--canvas-bg); }
      .ask p { margin: var(--space-xs) 0 var(--space-md); }
      .ask footer { display: flex; justify-content: flex-end; gap: var(--space-xs); }
      .ask button { padding: 6px 12px; border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); color: var(--ink); font: inherit; cursor: pointer; }
      /* A narrow window puts the sidebar above the view. */
      @media (max-width: 899px) {
        :host { grid-template-columns: minmax(0, 1fr); grid-template-rows: auto minmax(0, 1fr); }
        :host > erpl-splitter { display: none; }
      }
    `],p([Jt({context:E}),v({attribute:!1})],X.prototype,"transport",2),p([b()],X.prototype,"route",2),p([b()],X.prototype,"leaving",2),X=p([_("erpl-app-shell")],X);var Ir=t=>Object.entries(S(t)??{}).flatMap(([n,e])=>{let r=u(e);return r===null?[]:[[n,r]]});function ks(t){let n=u(t.low),e=u(t.high),r=[n,e].filter(Boolean).join(" – "),i=[u(t.op),r].filter(Boolean).join(" ");return{field:u(t.field)??u(t.name)??"",condition:i&&`${A(t.excluding)?"not ":""}${i}`,selected:A(t.selected)??!1,routine:u(t.routine)}}function Br(t){let n=S(t.dtp_settings);return n?{type:u(n.dtp_type),sourceName:u(n.source_name),sourceType:u(n.source_type),sourceSystem:u(n.source_system),targetName:u(n.target_name),targetType:u(n.target_type),updateMode:u(n.request_selection_mode),semanticGroup:z(n.semantic_groups),filterRoutine:u(n.filter_routine),settings:[n.extraction,n.execution,n.runtime,n.error_handling,n.dtp_execution,n.settings].flatMap(Ir).map(([e,r])=>[rt(e),Ct(r)]),flow:$(S(n.definition)?.program_flow).map(e=>u(e.name)??u(e.id)??"").filter(Boolean),filters:$(t.dtp_filters).sort((e,r)=>(R(e.ordinal)??0)-(R(r.ordinal)??0)).map(ks)}:null}var Cs={true:"Yes",false:"No"},_s={real_time:"Real-time delta",gen_delta_field:"Generic delta field",gen_delta_type:"Generic delta type",decimal_character:"Decimal character"},Ts=t=>t.replace(/^#\/\/\/[^/]*\//,"");function zr(t){let n=S(t.rsds_settings);if(!n)return null;let e=S(n.adapter),r=S(n.delta),i=$(e?.generic_property).map(s=>`${u(s.attribute)}=${u(s.value)??""}`);return{sourceSystem:u(n.source_system),type:u(n.rsds_type),deltaProcess:u(n.delta_process),applicationComponent:u(n.application_component),adapter:e&&([u(e.name)??u(e.kind),...i].filter(Boolean).join(" · ")||null),delta:[r?.properties,r?.generic_delta,r?.conversion].flatMap(Ir).filter(([s,o])=>!(s==="delta"&&o===n.delta_process)).map(([s,o])=>[_s[s]??rt(s),Cs[o]??Ts(o)]),segments:$(n.segments).map(s=>({id:u(s.id)??"",description:u(s.description),psaVersion:u(S(s.technical_segment_info)?.psa_version),dateFrom:u(s.date_from_field),dateTo:u(s.date_to_field),language:u(s.language_field)})),fields:$(t.rsds_fields).map(s=>({name:u(s.name)??"",dataType:u(s.data_type),conversion:u(s.conversion_routine),transfer:A(s.transfer)}))}}var Ur=["rows","columns","free"],qr={Equal:"=",NotEqual:"<>",GreaterThan:">",GreaterEqual:">=",LessThan:"<",LessEqual:"<=",TopN:"top",BottomN:"bottom",TopPercent:"top %",BottomPercent:"bottom %"},Ve=t=>u(S(t.description)?.value);function cn(t){return[...$(t.members),...$(t.child_members)].flatMap(n=>[n,...cn(n)])}function Ss(t){let n=e=>{let r=u(S(t[`${e}_value`])?.value);if(r===null)return null;let i=u(t[`${e}_value_desc`]);return i&&i!==r?`${r} (${i})`:r};return[n("from"),n("to")].filter(Boolean).join(" – ")}function Vr(t){let n=u(t.operator)??"Equal",e=Ss(t),r=n==="Between"?"":qr[n]??n;return`${A(t.exclude)?"not ":""}${[r,e].filter(Boolean).join(" ")}`}function Rs(t){return $(S(t.default_values)?.selections).flatMap(e=>$(e.tokens).map(Vr))}function As(t,n){let e=u(S(t.first_member)?.member),r=R(t.alert_level);return[e&&n.get(e),Vr(t),r===null?null:`(alert ${r})`].filter(Boolean).join(" ")}function Es(t,n){return $(t.conditions).map((e,r)=>({name:Ve(e)??`Condition ${r+1}`,active:A(e.active)??!0,rules:$(e.tokens).map(i=>As(i,n))}))}var ln=["good","critical","bad"];function Fr(t,n,e){let[r,i]=[n,e].map(s=>s==="#"?null:s);return t==="Between"?r&&i?`${r} to ${i}`:r?`from ${r}`:`up to ${i??""}`:`${qr[t??"Equal"]??t} ${r??""}`.trim()}function Os(t){let n=/^([a-z]+)([1-3])$/i.exec(u(t)??""),e=n?ln.indexOf(n[1].toLowerCase()):-1;if(n&&e>=0)return{rank:e*3+Number(n[2]),severity:ln[e]};let r=R(t);return{rank:r,severity:r===null?null:ln[Math.floor((r-1)/3)]??null}}function Ps(t,n,e){return Array.isArray(t.exceptions)?$(t.exceptions).map((r,i)=>({name:u(r.description)??`Exception ${i+1}`,active:A(r.active)??!0,keyFigures:$(r.key_figures).map(s=>u(s.name)??u(s.key_figure)??u(s.id)??""),levels:$(r.levels).map(s=>({rank:R(s.rank),severity:u(s.severity),range:Fr(u(s.operator),u(s.low),u(s.high))}))})):$(n.exceptions).map((r,i)=>{let s=$(r.tokens),o=[S(r.defined_cell_first_struc),...s.map(l=>S(l.first_member))].map(l=>e.get(u(l?.member)??"")).filter(l=>!!l);return{name:Ve(r)??`Exception ${i+1}`,active:A(r.active)??!0,keyFigures:[...new Set(o)],levels:s.map(l=>({...Os(l.alert_level),range:Fr(u(l.operator),u(S(l.from_value)?.value),u(S(l.to_value)?.value))}))}})}function Hr(t){if(!Array.isArray(t.query_components))return null;let n=$(t.query_components).sort((h,x)=>(R(h.ordinal)??0)-(R(x.ordinal)??0)),e=S(n.find(h=>h.role==="component")?.definition)??{},r=S(e.main_component)??{},i=$(e.sub_components),s=h=>u(h.component_type)??"",o=new Map,l=new Map;for(let h of Ur)for(let x of $(r[h])){let C=u(x.info_object_name);C&&o.set(`${h}/${C}`,x);for(let P of cn(x)){let W=u(P.id),se=Ve(P);W&&se&&l.set(W,se)}}let c=Ur.flatMap(h=>n.filter(x=>x.role===h).map(x=>{let C=u(x.name)??"",P=o.get(`${h}/${C}`),W=P?.kind==="CustomDimension",se=P&&W?cn(P).map(Ve).filter(Boolean).join(", "):"",pn=P?Ve(P):null;return{axis:h,name:C,structure:W,title:se?[pn,se].filter(Boolean).join(": "):pn}})),m=n.filter(h=>h.role==="filter"&&u(h.formula)!==null).map(h=>({name:u(h.name)??"",condition:u(h.formula),kind:S(h.attributes)?.usageType==="asFilter"?"Fixed":"Default"})),y=n.filter(h=>s(h)==="VARIABLE").map(h=>{let x=u(h.name)??"",C=i.find(P=>P.technical_name===x)??{};return{name:x,description:Ve(C),infoObject:u(C.info_object)??u(S(h.attributes)?.infoObject),type:u(C.type),represents:u(C.represents),inputType:u(C.input_type),processing:u(C.proc_type),defaults:Rs(C)}}),f=n.filter(h=>s(h)==="RESTRICTEDMEASURE"||s(h)==="CALCULATEDMEASURE"||(h.role==="member"||h.role==="definition")&&(s(h)==="selection"||s(h)==="formula")).map(h=>{let x=u(h.formula),C=s(h)==="RESTRICTEDMEASURE"||s(h)==="selection"&&(Array.isArray(h.restrictions)||!!x?.includes(" WHERE ")),P=u(h.exception_aggregation),W=u(h.exception_ref_iobj);return{name:u(h.name)??"",kind:C?"restricted":s(h)==="selection"?"basic":"calculated",definition:x,exception:P&&[P,W].filter(Boolean).join(" by ")}});return{infoProvider:u(e.info_provider),characteristics:c,filters:m,variables:y,keyFigures:f,conditions:Es(r,l),exceptions:Ps(e,r,l)}}function Ds(t){return{periods:R(t.periods),calculationType:u(t.calculation_type),stockKeyfigure:u(t.stock_keyfigure),demandKeyfigure:u(t.demand_keyfigure),timeGranularity:u(t.time_granularity)}}function Ms(t){let n=S(t.infoobject);if(!n)return null;let e=S(n.stock_coverage),r=u(n.iobj_type),i=u(n.inventory_type);return{iobjType:r,aggregation:u(n.aggregation),exceptionAggregation:u(n.exception_aggregation),exceptionRefIobj:u(n.exception_ref_iobj),unitIobj:u(n.unit_iobj),fixedUnit:u(n.fixed_unit),fixedCurrency:u(n.fixed_currency),decimals:R(n.decimals),inventoryType:i,inflowIobj:u(n.inflow_iobj),outflowIobj:u(n.outflow_iobj),valueChangeIobj:u(n.value_change_iobj),stockCoverage:e&&Ds(e),hasMasterData:A(n.has_master_data),hasTexts:A(n.has_texts),textsLanguageDependent:A(n.texts_language_dependent),textsTimeDependent:A(n.texts_time_dependent),hasHierarchies:A(n.has_hierarchies),hierarchyTimeDependency:u(S(n.hierarchy_props)?.time_dependency),compounding:z($(t.iobj_compounding).map(s=>s.compound_iobj)),attributes:$(t.iobj_attributes).map(s=>({name:u(s.attribute_iobj)??"",type:u(s.attr_type),timeDependent:A(s.time_dependent),navName:u(s.nav_name)})),isKeyFigure:r==="KYF",isNonCumulative:i==="1"||i==="2"}}var Jr={activate_data:["Activate data","activateData"],write_changelog:["Write change log","writeChangelog"],unique_records:["Unique data records","uniqueDataRecords"],direct_update:["Direct update","directUpdate"],planning_mode:["Planning mode","planningMode"],is_ncum:["Non-cumulative key figures","isNcum"],snapshot:["Snapshot scenario","snapShotScenario"],cube_delta_only:["Cube delta only","cubeDeltaOnly"]};function Ns(t){let n=S(t.adso_settings);if(!n)return null;let e=new Set(["ncumtim",...Object.values(Jr).map(([,s])=>s)]),r=[];for(let[s,[o]]of Object.entries(Jr)){let l=A(n[s]);l!==null&&r.push({label:o,value:l?"Yes":"No"})}let i=u(n.ncum_time);i!==null&&r.push({label:"Non-cumulative time characteristic",value:i});for(let[s,o]of Object.entries(S(n.settings)??{})){let l=u(o);!e.has(s)&&l!==null&&r.push({label:rt(s),value:Ct(l)})}return{modelType:u(n.model_type),rows:r}}function Ls(t){let n={};for(let[e,r]of Object.entries(t)){let i=u(r);i!==null&&(n[e]=i)}return n.join_type===n.joinType&&delete n.join_type,{leftFields:z(t.left_fields),rightFields:z(t.right_fields),properties:n}}function js(t){return["hcpr_settings","hcpr_nodes","hcpr_inputs","hcpr_mappings"].some(e=>e in t)?{nodes:$(t.hcpr_nodes).map(e=>({name:u(e.node)??"",type:u(e.node_type),isDefault:A(e.is_default)??!1,joins:$(e.joins).map(Ls)})),inputs:$(t.hcpr_inputs).map(e=>({node:u(e.node)??"",input:u(e.input)??"",alias:u(e.alias),provider:u(e.provider),providerType:u(e.provider_type)})),mappings:$(t.hcpr_mappings).map(e=>({node:u(e.node)??"",input:u(e.input)??"",target:u(e.target_field)??"",source:u(e.source_field),constant:typeof e.constant=="string"?e.constant:null,isNull:A(e.is_null)??!1}))}:null}function Is(t){if(!["trfn_settings","trfn_rules","trfn_routines"].some(r=>r in t))return null;let e=S(t.trfn_settings);return{sourceName:u(e?.source_name),sourceType:u(e?.source_type),targetName:u(e?.target_name),targetType:u(e?.target_type),rules:$(t.trfn_rules).map(r=>({ruleId:u(r.rule_id),groupId:u(r.group_id),ruleType:u(r.rule_type),kind:u(r.kind),sourceFields:z(r.source_fields),targetFields:z(r.target_fields),formula:u(r.formula),constant:u(r.constant),lookupObject:u(r.lookup_object),lookupType:u(r.lookup_type),routineClass:u(r.routine_class),routineMethod:u(r.routine_method)})),routines:$(t.trfn_routines).map(r=>({kind:u(r.kind),className:u(r.class_name),method:u(r.method),field:u(r.field),source:u(r.abap_source)}))}}function Bs(t){let n=S(Array.isArray(t)?t[0]:t);return n?u(n.reason)??"the system does not serve it":null}function Kr(t){if(!B(t))return null;let n=z(t.unknown_parts);return{raw:t,infoObject:Ms(t),adso:Ns(t),hcpr:js(t),trfn:Is(t),query:Hr(t),dtp:Br(t),rsds:zr(t),detailsUnavailable:Bs(t.details_unavailable),schemaComplete:A(t.schema_complete)??!0,unknownParts:n,unknownPartsTotal:R(t.unknown_parts_total)??n.length}}function zs(t){let n=S(t?.exception_aggregation),e=u(n?.type);if(!n||e===null)return null;let r=z(n.ref_characteristics),i=r.length?r.join(", "):u(n.ref_characteristic);return i===null?e:`${e} by ${i}`}function Us(t){let n=S(t.annotations);return{name:g(t.name)??"",dataType:g(t.data_type),role:g(t.role),description:g(t.description),length:R(t.length),decimals:R(t.decimals),aggregation:g(t.aggregation),unit:g(t.unit),formula:g(t.formula),isKey:A(t.is_key)??!1,checkTable:g(t.check_table),fixedValues:Array.isArray(t.fixed_values)?t.fixed_values:null,sourceExpression:g(t.source_expression),annotations:Array.isArray(t.annotations)?t.annotations:null,notes:n,exceptionAggregation:zs(n),nonCumulative:n?.non_cumulative===!0}}function Pt(t){let n=g(t.biz_curated_by),e=g(t.biz_curated_at);return{id:g(t.id)??"",domain:g(t.domain)??"",objectType:g(t.object_type)??"",objectSubtype:g(t.object_subtype),technicalName:g(t.technical_name)??"",displayName:g(t.display_name)??"",packageOrInfoarea:g(t.package_or_infoarea),bizDefinition:g(t.biz_definition),bizOwner:g(t.biz_owner),bizLob:g(t.biz_lob),bizConfidentiality:g(t.biz_confidentiality),bizCuratedBy:n,bizCuratedAt:e,extractedAt:g(t.extracted_at),changedAt:g(t.changed_at),sourceTable:g(t.source_table),fields:$(t.fields).map(Us),bw:Kr(t.bw),isCurated:n!==null||e!==null}}function Fs(t){let n=Pt(t);return{...n,isCurated:n.isCurated||t.curated===!0}}function Wr(t){return{hits:$(t.hits).map(n=>({entity:Fs(n),score:typeof n.score=="number"?n.score:0,similar:typeof n.curated=="boolean"&&typeof n.score=="number"&&n.score<=100})),hasMore:A(t.has_more)??!1,nextCursor:R(t.next_cursor)}}function Qr(t){return{id:g(t.id)??"",fromId:g(t.from_id)??"",toId:g(t.to_id)??"",kind:g(t.kind)??"",kinds:z(t.kinds).length?z(t.kinds):[g(t.kind)??""],fromSubtype:g(t.from_subtype)??g(t.from_object_subtype),toSubtype:g(t.to_subtype)??g(t.to_object_subtype),resolution:g(t.resolution)??"",detail:S(t.detail),depth:R(t.depth),fromTechnicalName:g(t.from_technical_name),fromObjectType:g(t.from_object_type),fromDisplayName:g(t.from_display_name),toTechnicalName:g(t.to_technical_name),toObjectType:g(t.to_object_type),toDisplayName:g(t.to_display_name)}}function dn(t){return{edges:$(t.edges).map(Qr),hasMore:A(t.has_more)??!1,nextCursor:R(t.next_cursor)}}function Gr(t){return{chain:$(t.chain).map(Qr),truncated:A(t.truncated)??!1,truncatedBy:g(t.truncated_by)}}function Yr(t){return $(t.fields).map(n=>({name:g(n.name)??"",formula:g(n.formula)??""}))}function qs(t){return{id:g(t.id)??"",startedAt:g(t.started_at)??"",finishedAt:g(t.finished_at)??"",mode:g(t.mode)??"",scope:g(t.scope)??"",added:R(t.added)??0,changed:R(t.changed)??0,removed:R(t.removed)??0,unchanged:R(t.unchanged)??0,status:g(t.status)??"",warnings:(Array.isArray(t.warnings)?t.warnings:[]).flatMap(Vs),warningCount:R(t.warning_count)??(Array.isArray(t.warnings)?t.warnings.length:0),incompleteScopes:z(t.incomplete_scopes)}}function Vs(t){if(typeof t=="string")return[{message:t,count:1}];let n=S(t),e=g(n?.message);return e===null?[]:[{message:e,count:R(n?.count)??1}]}function Zr(t){return $(t.runs).map(qs)}function Xr(t){let n=S(t.cache_last_run);return{entityCount:R(t.entity_count)??0,fieldCount:R(t.field_count)??0,edgeCount:R(t.edge_count)??0,unresolvedEdgeCount:R(t.unresolved_edge_count)??0,curatedEntityCount:R(t.curated_entity_count)??0,schemaVersion:R(t.schema_version)??0,systemSid:g(t.system_sid),systemSids:Array.isArray(t.system_sids)?t.system_sids.map(String):[],cacheSyncedAt:g(t.cache_synced_at),cacheSyncedScope:g(t.cache_synced_scope),cacheLastRun:n&&{finishedAt:g(n.finished_at)??"",scope:g(n.scope)??"",status:g(n.status)??""}}}function ei(t){return{domain:g(t.domain)??"",objectType:g(t.object_type)??"",count:R(t.count)??0}}function ti(t){return $(t.types).map(ei)}function ni(t){return $(t.subtypes).map(n=>({...ei(n),objectSubtype:g(n.object_subtype)??""}))}function ri(t){return{svg:g(t.svg),renderer:g(t.renderer)??"none",reason:g(t.reason),nodes:$(t.nodes).map(n=>({id:g(n.id)??"",technicalName:g(n.technical_name)??"",objectType:g(n.object_type)??"",displayName:g(n.display_name)??"",depth:R(n.depth)??0})),edges:$(t.edges).map(n=>({fromId:g(n.from_id)??"",toId:g(n.to_id)??"",kind:g(n.kind)??""})),truncated:A(t.truncated)??!1}}var I=class extends Error{constructor(e,r,i){super(r);this.kind=e;this.name="CatalogError";this.code=i}};function ii(t){let{code:n,message:e}=t??{};return new I("rpc",typeof e=="string"?e:"Unknown MCP error",typeof n=="number"?n:void 0)}function si(t){if(t instanceof I)return t;let n=t instanceof Error?t.message:String(t);return new I("transport",n)}var Hs=t=>Object.fromEntries(Object.entries(t).filter(([,n])=>n!==void 0));function Js(t){let n=Array.isArray(t.content)?t.content[0]:void 0,e=B(n)&&typeof n.text=="string"?n.text:"The tool failed";try{let r=JSON.parse(e),i=B(r)&&B(r.error)?r.error:r;if(B(i)&&typeof i.message=="string")return new I("tool",i.message)}catch{}return new I("tool",e)}function Ks(t){if(!B(t))throw new I("protocol","Empty response from the MCP server");if(t.isError===!0)throw Js(t);if(B(t.structuredContent))return t.structuredContent;let n=Array.isArray(t.content)?t.content[0]:void 0;if(B(n)&&typeof n.text=="string"){try{let e=JSON.parse(n.text);if(B(e))return e}catch{}throw new I("protocol","The tool returned no JSON object")}throw new I("protocol","The tool returned no content")}var Dt=class{async callTool(n,e={}){return Ks(await this.toolsCall(n,Hs(e)))}async search(n,e={}){return Wr(await this.callTool("catalog_search",{query:n,mode:e.mode,max_results:e.maxResults,cursor:e.cursor,domain:e.domain,object_type:e.objectType,subtype:e.objectSubtype,curated_only:e.curatedOnly}))}async getEntity(n){try{return Pt(await this.callTool("catalog_get",{id:n,sections:["all"]}))}catch(e){if(e instanceof I&&e.message.startsWith("No entity with id"))return null;throw e}}async whereUsed(n,e={}){let r={id:n,max_results:e.maxResults,cursor:e.cursor};return dn(await this.callTool("catalog_where_used",r))}async edgesFrom(n,e={}){return dn(await this.callTool("catalog_edges",{id:n,kinds:e.kinds?.length?e.kinds:void 0,max_results:e.maxResults,cursor:e.cursor}))}async lineage(n,e={}){let r={id:n,max_depth:e.maxDepth,direction:e.direction};return Gr(await this.callTool("catalog_lineage",r))}async lineageDiagram(n,e={}){let{direction:r,maxDepth:i,variant:s}=e,o={id:n,direction:r,max_depth:i,variant:s};return ri(await this.callTool("catalog_lineage_diagram",o))}async driverTree(n){return Yr(await this.callTool("catalog_driver_tree",{id:n}))}async syncStatus(n={}){let e={max_results:n.maxResults};return Zr(await this.callTool("catalog_sync_status",e))}async stats(){return Xr(await this.callTool("catalog_stats"))}async objectTypes(n){let e={query:n||void 0};return ti(await this.callTool("catalog_object_types",e))}async objectSubtypes(n){let e={query:n||void 0};return ni(await this.callTool("catalog_object_subtypes",e))}async annotate(n,e){let{definition:r,owner:i,lob:s,confidentiality:o}=e;await this.callTool("catalog_annotate",{id:n,definition:r,owner:i,lob:s,confidentiality:o})}};var oi="erpl-adt.token",Mt=class{constructor(n=window){this.page=n;this.memory="";this.takeFromAddress()}get(){this.takeFromAddress();try{return this.page.sessionStorage.getItem(oi)??this.memory}catch{return this.memory}}ask(n){let e=this.get();return e&&e!==n?Promise.resolve(e):(this.asking??=this.prompt(n!=="").finally(()=>{this.asking=void 0}),this.asking)}keep(n){this.memory=n;try{this.page.sessionStorage.setItem(oi,n)}catch{}}takeFromAddress(){let{pathname:n,search:e,hash:r}=this.page.location,i=r.replace(/^#/,"").split("&"),s=i.find(c=>c.startsWith("token="));if(s===void 0)return;let o=i.filter(c=>!c.startsWith("token=")).join("&");this.page.history.replaceState(this.page.history.state,"",`${n}${e}${o?`#${o}`:""}`);let l=s.slice(6);try{l=decodeURIComponent(l)}catch{}l&&this.keep(l)}prompt(n){let e=this.page.document,r=e.createElement("dialog");r.setAttribute("data-erpl-token",""),r.setAttribute("aria-label","Access token");let i=e.createElement("form"),s=e.createElement("p");s.textContent=n?"That access token was not accepted. Enter the one the server was started with.":"This catalog needs an access token. Enter the one the server was started with.";let o=e.createElement("input");o.type="password",o.required=!0,o.autocomplete="off",o.setAttribute("aria-label","Access token");let l=e.createElement("button");return l.type="submit",l.textContent="Open catalog",i.append(s,o,l),r.append(i),e.body.append(r),new Promise(c=>{let m=y=>{r.remove(),y&&this.keep(y),c(y)};i.addEventListener("submit",y=>{y.preventDefault();let f=o.value.trim();f&&m(f)}),r.addEventListener("cancel",()=>m(null)),typeof r.showModal=="function"?r.showModal():r.setAttribute("open",""),o.focus()})}};var Nt=class extends Dt{constructor(e={}){super();this.nextId=1;this.url=`${(e.baseUrl??"").replace(/\/+$/,"")}/mcp`,this.fetch=e.fetch??((r,i)=>fetch(r,i)),this.timeoutMs=e.timeoutMs??3e4,this.tokens=e.tokens??(!e.baseUrl&&!e.fetch&&typeof window<"u"?new Mt:void 0)}async post(e,r,i){try{let s=await this.fetch(this.url,{method:"POST",headers:{"Content-Type":"application/json",...i?{Authorization:`Bearer ${i}`}:{}},body:JSON.stringify({jsonrpc:"2.0",id:this.nextId++,method:"tools/call",params:{name:e,arguments:r}}),signal:AbortSignal.timeout(this.timeoutMs)});return{response:s,body:await s.text()}}catch(s){throw si(s)}}async toolsCall(e,r){let i=this.tokens?.get()??"",{response:s,body:o}=await this.post(e,r,i);for(;s.status===401&&this.tokens;){let c=await this.tokens.ask(i);if(c===null)break;i=c,{response:s,body:o}=await this.post(e,r,i)}if(s.status===401&&this.tokens)throw new I("transport","The catalog server needs an access token");let l;try{l=JSON.parse(o)}catch{}if(l?.error)throw ii(l.error);if(!s.ok)throw new I("transport",`The catalog server answered HTTP ${s.status}`);if(!l)throw new I("protocol","The catalog server did not answer with JSON");return l.result}};var ai=document.querySelector("erpl-app-shell");ai instanceof X&&(ai.transport=new Nt);
