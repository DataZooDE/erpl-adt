var Bi=Object.defineProperty;var Fi=Object.getOwnPropertyDescriptor;var p=(r,n,e,t)=>{for(var i=t>1?void 0:t?Fi(n,e):n,s=r.length-1,o;s>=0;s--)(o=r[s])&&(i=(t?o(n,e,i):o(i))||i);return t&&i&&Bi(n,e,i),i};var ht=globalThis,gt=ht.ShadowRoot&&(ht.ShadyCSS===void 0||ht.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,Qt=Symbol(),Or=new WeakMap,et=class{constructor(n,e,t){if(this._$cssResult$=!0,t!==Qt)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=n,this.t=e}get styleSheet(){let n=this.o,e=this.t;if(gt&&n===void 0){let t=e!==void 0&&e.length===1;t&&(n=Or.get(e)),n===void 0&&((this.o=n=new CSSStyleSheet).replaceSync(this.cssText),t&&Or.set(e,n))}return n}toString(){return this.cssText}},Nr=r=>new et(typeof r=="string"?r:r+"",void 0,Qt),T=(r,...n)=>{let e=r.length===1?r[0]:n.reduce((t,i,s)=>t+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(i)+r[s+1],r[0]);return new et(e,r,Qt)},Pr=(r,n)=>{if(gt)r.adoptedStyleSheets=n.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of n){let t=document.createElement("style"),i=ht.litNonce;i!==void 0&&t.setAttribute("nonce",i),t.textContent=e.cssText,r.appendChild(t)}},Xt=gt?r=>r:r=>r instanceof CSSStyleSheet?(n=>{let e="";for(let t of n.cssRules)e+=t.cssText;return Nr(e)})(r):r;var{is:zi,defineProperty:qi,getOwnPropertyDescriptor:Ui,getOwnPropertyNames:Vi,getOwnPropertySymbols:Hi,getPrototypeOf:Ji}=Object,ft=globalThis,Dr=ft.trustedTypes,Ki=Dr?Dr.emptyScript:"",Wi=ft.reactiveElementPolyfillSupport,tt=(r,n)=>r,rt={toAttribute(r,n){switch(n){case Boolean:r=r?Ki:null;break;case Object:case Array:r=r==null?r:JSON.stringify(r)}return r},fromAttribute(r,n){let e=r;switch(n){case Boolean:e=r!==null;break;case Number:e=r===null?null:Number(r);break;case Object:case Array:try{e=JSON.parse(r)}catch{e=null}}return e}},vt=(r,n)=>!zi(r,n),Ir={attribute:!0,type:String,converter:rt,reflect:!1,useDefault:!1,hasChanged:vt};Symbol.metadata??=Symbol("metadata"),ft.litPropertyMetadata??=new WeakMap;var le=class extends HTMLElement{static addInitializer(n){this._$Ei(),(this.l??=[]).push(n)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(n,e=Ir){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(n)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(n,e),!e.noAccessor){let t=Symbol(),i=this.getPropertyDescriptor(n,t,e);i!==void 0&&qi(this.prototype,n,i)}}static getPropertyDescriptor(n,e,t){let{get:i,set:s}=Ui(this.prototype,n)??{get(){return this[e]},set(o){this[e]=o}};return{get:i,set(o){let l=i?.call(this);s?.call(this,o),this.requestUpdate(n,l,t)},configurable:!0,enumerable:!0}}static getPropertyOptions(n){return this.elementProperties.get(n)??Ir}static _$Ei(){if(this.hasOwnProperty(tt("elementProperties")))return;let n=Ji(this);n.finalize(),n.l!==void 0&&(this.l=[...n.l]),this.elementProperties=new Map(n.elementProperties)}static finalize(){if(this.hasOwnProperty(tt("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(tt("properties"))){let e=this.properties,t=[...Vi(e),...Hi(e)];for(let i of t)this.createProperty(i,e[i])}let n=this[Symbol.metadata];if(n!==null){let e=litPropertyMetadata.get(n);if(e!==void 0)for(let[t,i]of e)this.elementProperties.set(t,i)}this._$Eh=new Map;for(let[e,t]of this.elementProperties){let i=this._$Eu(e,t);i!==void 0&&this._$Eh.set(i,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(n){let e=[];if(Array.isArray(n)){let t=new Set(n.flat(1/0).reverse());for(let i of t)e.unshift(Xt(i))}else n!==void 0&&e.push(Xt(n));return e}static _$Eu(n,e){let t=e.attribute;return t===!1?void 0:typeof t=="string"?t:typeof n=="string"?n.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(n=>this.enableUpdating=n),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(n=>n(this))}addController(n){(this._$EO??=new Set).add(n),this.renderRoot!==void 0&&this.isConnected&&n.hostConnected?.()}removeController(n){this._$EO?.delete(n)}_$E_(){let n=new Map,e=this.constructor.elementProperties;for(let t of e.keys())this.hasOwnProperty(t)&&(n.set(t,this[t]),delete this[t]);n.size>0&&(this._$Ep=n)}createRenderRoot(){let n=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return Pr(n,this.constructor.elementStyles),n}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(n=>n.hostConnected?.())}enableUpdating(n){}disconnectedCallback(){this._$EO?.forEach(n=>n.hostDisconnected?.())}attributeChangedCallback(n,e,t){this._$AK(n,t)}_$ET(n,e){let t=this.constructor.elementProperties.get(n),i=this.constructor._$Eu(n,t);if(i!==void 0&&t.reflect===!0){let s=(t.converter?.toAttribute!==void 0?t.converter:rt).toAttribute(e,t.type);this._$Em=n,s==null?this.removeAttribute(i):this.setAttribute(i,s),this._$Em=null}}_$AK(n,e){let t=this.constructor,i=t._$Eh.get(n);if(i!==void 0&&this._$Em!==i){let s=t.getPropertyOptions(i),o=typeof s.converter=="function"?{fromAttribute:s.converter}:s.converter?.fromAttribute!==void 0?s.converter:rt;this._$Em=i;let l=o.fromAttribute(e,s.type);this[i]=l??this._$Ej?.get(i)??l,this._$Em=null}}requestUpdate(n,e,t,i=!1,s){if(n!==void 0){let o=this.constructor;if(i===!1&&(s=this[n]),t??=o.getPropertyOptions(n),!((t.hasChanged??vt)(s,e)||t.useDefault&&t.reflect&&s===this._$Ej?.get(n)&&!this.hasAttribute(o._$Eu(n,t))))return;this.C(n,e,t)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(n,e,{useDefault:t,reflect:i,wrapped:s},o){t&&!(this._$Ej??=new Map).has(n)&&(this._$Ej.set(n,o??e??this[n]),s!==!0||o!==void 0)||(this._$AL.has(n)||(this.hasUpdated||t||(e=void 0),this._$AL.set(n,e)),i===!0&&this._$Em!==n&&(this._$Eq??=new Set).add(n))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let n=this.scheduleUpdate();return n!=null&&await n,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[i,s]of this._$Ep)this[i]=s;this._$Ep=void 0}let t=this.constructor.elementProperties;if(t.size>0)for(let[i,s]of t){let{wrapped:o}=s,l=this[i];o!==!0||this._$AL.has(i)||l===void 0||this.C(i,void 0,s,l)}}let n=!1,e=this._$AL;try{n=this.shouldUpdate(e),n?(this.willUpdate(e),this._$EO?.forEach(t=>t.hostUpdate?.()),this.update(e)):this._$EM()}catch(t){throw n=!1,this._$EM(),t}n&&this._$AE(e)}willUpdate(n){}_$AE(n){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(n)),this.updated(n)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(n){return!0}update(n){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(n){}firstUpdated(n){}};le.elementStyles=[],le.shadowRootOptions={mode:"open"},le[tt("elementProperties")]=new Map,le[tt("finalized")]=new Map,Wi?.({ReactiveElement:le}),(ft.reactiveElementVersions??=[]).push("2.1.2");var er=globalThis,Mr=r=>r,bt=er.trustedTypes,Lr=bt?bt.createPolicy("lit-html",{createHTML:r=>r}):void 0,tr="$lit$",de=`lit$${Math.random().toFixed(9).slice(2)}$`,rr="?"+de,Gi=`<${rr}>`,Ae=document,it=()=>Ae.createComment(""),st=r=>r===null||typeof r!="object"&&typeof r!="function",nr=Array.isArray,Ur=r=>nr(r)||typeof r?.[Symbol.iterator]=="function",Zt=`[ 	
\f\r]`,nt=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,jr=/-->/g,Br=/>/g,Ce=RegExp(`>|${Zt}(?:([^\\s"'>=/]+)(${Zt}*=${Zt}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),Fr=/'/g,zr=/"/g,Vr=/^(?:script|style|textarea|title)$/i,ir=r=>(n,...e)=>({_$litType$:r,strings:n,values:e}),a=ir(1),at=ir(2),na=ir(3),V=Symbol.for("lit-noChange"),d=Symbol.for("lit-nothing"),qr=new WeakMap,Se=Ae.createTreeWalker(Ae,129);function Hr(r,n){if(!nr(r)||!r.hasOwnProperty("raw"))throw Error("invalid template strings array");return Lr!==void 0?Lr.createHTML(n):n}var Jr=(r,n)=>{let e=r.length-1,t=[],i,s=n===2?"<svg>":n===3?"<math>":"",o=nt;for(let l=0;l<e;l++){let c=r[l],h,v,g=-1,f=0;for(;f<c.length&&(o.lastIndex=f,v=o.exec(c),v!==null);)f=o.lastIndex,o===nt?v[1]==="!--"?o=jr:v[1]!==void 0?o=Br:v[2]!==void 0?(Vr.test(v[2])&&(i=RegExp("</"+v[2],"g")),o=Ce):v[3]!==void 0&&(o=Ce):o===Ce?v[0]===">"?(o=i??nt,g=-1):v[1]===void 0?g=-2:(g=o.lastIndex-v[2].length,h=v[1],o=v[3]===void 0?Ce:v[3]==='"'?zr:Fr):o===zr||o===Fr?o=Ce:o===jr||o===Br?o=nt:(o=Ce,i=void 0);let x=o===Ce&&r[l+1].startsWith("/>")?" ":"";s+=o===nt?c+Gi:g>=0?(t.push(h),c.slice(0,g)+tr+c.slice(g)+de+x):c+de+(g===-2?l:x)}return[Hr(r,s+(r[e]||"<?>")+(n===2?"</svg>":n===3?"</math>":"")),t]},ot=class r{constructor({strings:n,_$litType$:e},t){let i;this.parts=[];let s=0,o=0,l=n.length-1,c=this.parts,[h,v]=Jr(n,e);if(this.el=r.createElement(h,t),Se.currentNode=this.el.content,e===2||e===3){let g=this.el.content.firstChild;g.replaceWith(...g.childNodes)}for(;(i=Se.nextNode())!==null&&c.length<l;){if(i.nodeType===1){if(i.hasAttributes())for(let g of i.getAttributeNames())if(g.endsWith(tr)){let f=v[o++],x=i.getAttribute(g).split(de),$=/([.?@])?(.*)/.exec(f);c.push({type:1,index:s,name:$[2],strings:x,ctor:$[1]==="."?wt:$[1]==="?"?xt:$[1]==="@"?$t:Ee}),i.removeAttribute(g)}else g.startsWith(de)&&(c.push({type:6,index:s}),i.removeAttribute(g));if(Vr.test(i.tagName)){let g=i.textContent.split(de),f=g.length-1;if(f>0){i.textContent=bt?bt.emptyScript:"";for(let x=0;x<f;x++)i.append(g[x],it()),Se.nextNode(),c.push({type:2,index:++s});i.append(g[f],it())}}}else if(i.nodeType===8)if(i.data===rr)c.push({type:2,index:s});else{let g=-1;for(;(g=i.data.indexOf(de,g+1))!==-1;)c.push({type:7,index:s}),g+=de.length-1}s++}}static createElement(n,e){let t=Ae.createElement("template");return t.innerHTML=n,t}};function Re(r,n,e=r,t){if(n===V)return n;let i=t!==void 0?e._$Co?.[t]:e._$Cl,s=st(n)?void 0:n._$litDirective$;return i?.constructor!==s&&(i?._$AO?.(!1),s===void 0?i=void 0:(i=new s(r),i._$AT(r,e,t)),t!==void 0?(e._$Co??=[])[t]=i:e._$Cl=i),i!==void 0&&(n=Re(r,i._$AS(r,n.values),i,t)),n}var yt=class{constructor(n,e){this._$AV=[],this._$AN=void 0,this._$AD=n,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(n){let{el:{content:e},parts:t}=this._$AD,i=(n?.creationScope??Ae).importNode(e,!0);Se.currentNode=i;let s=Se.nextNode(),o=0,l=0,c=t[0];for(;c!==void 0;){if(o===c.index){let h;c.type===2?h=new Fe(s,s.nextSibling,this,n):c.type===1?h=new c.ctor(s,c.name,c.strings,this,n):c.type===6&&(h=new kt(s,this,n)),this._$AV.push(h),c=t[++l]}o!==c?.index&&(s=Se.nextNode(),o++)}return Se.currentNode=Ae,i}p(n){let e=0;for(let t of this._$AV)t!==void 0&&(t.strings!==void 0?(t._$AI(n,t,e),e+=t.strings.length-2):t._$AI(n[e])),e++}},Fe=class r{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(n,e,t,i){this.type=2,this._$AH=d,this._$AN=void 0,this._$AA=n,this._$AB=e,this._$AM=t,this.options=i,this._$Cv=i?.isConnected??!0}get parentNode(){let n=this._$AA.parentNode,e=this._$AM;return e!==void 0&&n?.nodeType===11&&(n=e.parentNode),n}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(n,e=this){n=Re(this,n,e),st(n)?n===d||n==null||n===""?(this._$AH!==d&&this._$AR(),this._$AH=d):n!==this._$AH&&n!==V&&this._(n):n._$litType$!==void 0?this.$(n):n.nodeType!==void 0?this.T(n):Ur(n)?this.k(n):this._(n)}O(n){return this._$AA.parentNode.insertBefore(n,this._$AB)}T(n){this._$AH!==n&&(this._$AR(),this._$AH=this.O(n))}_(n){this._$AH!==d&&st(this._$AH)?this._$AA.nextSibling.data=n:this.T(Ae.createTextNode(n)),this._$AH=n}$(n){let{values:e,_$litType$:t}=n,i=typeof t=="number"?this._$AC(n):(t.el===void 0&&(t.el=ot.createElement(Hr(t.h,t.h[0]),this.options)),t);if(this._$AH?._$AD===i)this._$AH.p(e);else{let s=new yt(i,this),o=s.u(this.options);s.p(e),this.T(o),this._$AH=s}}_$AC(n){let e=qr.get(n.strings);return e===void 0&&qr.set(n.strings,e=new ot(n)),e}k(n){nr(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,t,i=0;for(let s of n)i===e.length?e.push(t=new r(this.O(it()),this.O(it()),this,this.options)):t=e[i],t._$AI(s),i++;i<e.length&&(this._$AR(t&&t._$AB.nextSibling,i),e.length=i)}_$AR(n=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);n!==this._$AB;){let t=Mr(n).nextSibling;Mr(n).remove(),n=t}}setConnected(n){this._$AM===void 0&&(this._$Cv=n,this._$AP?.(n))}},Ee=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(n,e,t,i,s){this.type=1,this._$AH=d,this._$AN=void 0,this.element=n,this.name=e,this._$AM=i,this.options=s,t.length>2||t[0]!==""||t[1]!==""?(this._$AH=Array(t.length-1).fill(new String),this.strings=t):this._$AH=d}_$AI(n,e=this,t,i){let s=this.strings,o=!1;if(s===void 0)n=Re(this,n,e,0),o=!st(n)||n!==this._$AH&&n!==V,o&&(this._$AH=n);else{let l=n,c,h;for(n=s[0],c=0;c<s.length-1;c++)h=Re(this,l[t+c],e,c),h===V&&(h=this._$AH[c]),o||=!st(h)||h!==this._$AH[c],h===d?n=d:n!==d&&(n+=(h??"")+s[c+1]),this._$AH[c]=h}o&&!i&&this.j(n)}j(n){n===d?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,n??"")}},wt=class extends Ee{constructor(){super(...arguments),this.type=3}j(n){this.element[this.name]=n===d?void 0:n}},xt=class extends Ee{constructor(){super(...arguments),this.type=4}j(n){this.element.toggleAttribute(this.name,!!n&&n!==d)}},$t=class extends Ee{constructor(n,e,t,i,s){super(n,e,t,i,s),this.type=5}_$AI(n,e=this){if((n=Re(this,n,e,0)??d)===V)return;let t=this._$AH,i=n===d&&t!==d||n.capture!==t.capture||n.once!==t.once||n.passive!==t.passive,s=n!==d&&(t===d||i);i&&this.element.removeEventListener(this.name,this,t),s&&this.element.addEventListener(this.name,this,n),this._$AH=n}handleEvent(n){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,n):this._$AH.handleEvent(n)}},kt=class{constructor(n,e,t){this.element=n,this.type=6,this._$AN=void 0,this._$AM=e,this.options=t}get _$AU(){return this._$AM._$AU}_$AI(n){Re(this,n)}},Kr={M:tr,P:de,A:rr,C:1,L:Jr,R:yt,D:Ur,V:Re,I:Fe,H:Ee,N:xt,U:$t,B:wt,F:kt},Yi=er.litHtmlPolyfillSupport;Yi?.(ot,Fe),(er.litHtmlVersions??=[]).push("3.3.3");var Wr=(r,n,e)=>{let t=e?.renderBefore??n,i=t._$litPart$;if(i===void 0){let s=e?.renderBefore??null;t._$litPart$=i=new Fe(n.insertBefore(it(),s),s,void 0,e??{})}return i._$AI(r),i};var sr=globalThis,_=class extends le{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let n=super.createRenderRoot();return this.renderOptions.renderBefore??=n.firstChild,n}update(n){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(n),this._$Do=Wr(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return V}};_._$litElement$=!0,_.finalized=!0,sr.litElementHydrateSupport?.({LitElement:_});var Qi=sr.litElementPolyfillSupport;Qi?.({LitElement:_});(sr.litElementVersions??=[]).push("4.2.2");var C=r=>(n,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(r,n)}):customElements.define(r,n)};var Xi={attribute:!0,type:String,converter:rt,reflect:!1,hasChanged:vt},Zi=(r=Xi,n,e)=>{let{kind:t,metadata:i}=e,s=globalThis.litPropertyMetadata.get(i);if(s===void 0&&globalThis.litPropertyMetadata.set(i,s=new Map),t==="setter"&&((r=Object.create(r)).wrapped=!0),s.set(e.name,r),t==="accessor"){let{name:o}=e;return{set(l){let c=n.get.call(this);n.set.call(this,l),this.requestUpdate(o,c,r,!0,l)},init(l){return l!==void 0&&this.C(o,void 0,r,l),l}}}if(t==="setter"){let{name:o}=e;return function(l){let c=this[o];n.call(this,l),this.requestUpdate(o,c,r,!0,l)}}throw Error("Unsupported decorator location: "+t)};function y(r){return(n,e)=>typeof e=="object"?Zi(r,n,e):((t,i,s)=>{let o=i.hasOwnProperty(s);return i.constructor.createProperty(s,t),o?Object.getOwnPropertyDescriptor(i,s):void 0})(r,n,e)}function b(r){return y({...r,state:!0,attribute:!1})}var Oe=(r,n,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof n!="object"&&Object.defineProperty(r,n,e),e);function Gr(r,n){return(e,t,i)=>{let s=o=>o.renderRoot?.querySelector(r)??null;if(n){let{get:o,set:l}=typeof t=="object"?e:i??(()=>{let c=Symbol();return{get(){return this[c]},set(h){this[c]=h}}})();return Oe(e,t,{get(){let c=o.call(this);return c===void 0&&(c=s(this),(c!==null||this.hasUpdated)&&l.call(this,c)),c}})}return Oe(e,t,{get(){return s(this)}})}}var S=T`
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
`,G=T`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var Ne=class extends _{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};Ne.styles=[S,G,T`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],p([y()],Ne.prototype,"text",2),p([y({type:Boolean,reflect:!0,attribute:"on-sidebar"})],Ne.prototype,"onSidebar",2),Ne=p([C("erpl-section-label")],Ne);var he=class extends Event{constructor(n,e,t,i){super("context-request",{bubbles:!0,composed:!0}),this.context=n,this.contextTarget=e,this.callback=t,this.subscribe=i??!1}};var ze=class{constructor(n,e,t,i){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(s,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=s,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(s,o)),this.unsubscribe=o},this.host=n,e.context!==void 0){let s=e;this.context=s.context,this.callback=s.callback,this.subscribe=s.subscribe??!1}else this.context=e,this.callback=t,this.subscribe=i??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new he(this.context,this.host,this.t,this.subscribe))}};var _t=class{get value(){return this.o}set value(n){this.setValue(n)}setValue(n,e=!1){let t=e||!Object.is(n,this.o);this.o=n,t&&this.updateObservers()}constructor(n){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:t}]of this.subscriptions)e(this.o,t)},n!==void 0&&(this.value=n)}addCallback(n,e,t){if(!t)return void n(this.value);this.subscriptions.has(n)||this.subscriptions.set(n,{disposer:()=>{this.subscriptions.delete(n)},consumerHost:e});let{disposer:i}=this.subscriptions.get(n);n(this.value,i)}clearCallbacks(){this.subscriptions.clear()}};var or=class extends Event{constructor(n,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=n,this.contextTarget=e}},qe=class extends _t{constructor(n,e,t){super(e.context!==void 0?e.initialValue:t),this.onContextRequest=i=>{if(i.context!==this.context)return;let s=i.contextTarget??i.composedPath()[0];s!==this.host&&(i.stopPropagation(),this.addCallback(i.callback,s,i.subscribe))},this.onProviderRequest=i=>{if(i.context!==this.context||(i.contextTarget??i.composedPath()[0])===this.host)return;let s=new Set;for(let[o,{consumerHost:l}]of this.subscriptions)s.has(o)||(s.add(o),l.dispatchEvent(new he(this.context,l,o,!0)));i.stopPropagation()},this.host=n,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new or(this.context,this.host))}};function ar({context:r}){return(n,e)=>{let t=new WeakMap;if(typeof e=="object")return{get(){return n.get.call(this)},set(i){return t.get(this).setValue(i),n.set.call(this,i)},init(i){return t.set(this,new qe(this,{context:r,initialValue:i})),i}};{n.constructor.addInitializer((o=>{t.set(o,new qe(o,{context:r}))}));let i=Object.getOwnPropertyDescriptor(n,e),s;if(i===void 0){let o=new WeakMap;s={get(){return o.get(this)},set(l){t.get(this).setValue(l),o.set(this,l)},configurable:!0,enumerable:!0}}else{let o=i.set;s={...i,set(l){t.get(this).setValue(l),o?.call(this,l)}}}return void Object.defineProperty(n,e,s)}}}function O({context:r,subscribe:n}){return(e,t)=>{typeof t=="object"?t.addInitializer((function(){new ze(this,{context:r,callback:i=>{e.set.call(this,i)},subscribe:n})})):e.constructor.addInitializer((i=>{new ze(i,{context:r,callback:s=>{i[t]=s},subscribe:n})}))}}var ge=["used-by","depends-on","upstream","downstream","lineage","fields","drivers"],dr=["graph","table"],lr={name:"discover"};function ts(r){let[n="",e=""]=r.split("?",2),t=new URLSearchParams(e),i;try{i=n.split("/").filter(Boolean).map(decodeURIComponent)}catch{return lr}let[s,o,l]=i;if(i.length===0){let c=t.get("domain");return c?{name:"discover",domain:c}:lr}if(s==="admin"&&i.length===2&&o==="sync")return{name:o};if(s==="admin"&&i.length===2&&o==="feed"){let c=t.get("entity");return c?{name:o,entity:c}:{name:o}}if(s==="curate"&&o&&i.length===2)return{name:"curate",id:o};if(s==="entity"&&o&&i.length===2)return{name:"entity",id:o};if(s==="entity"&&o&&i.length===3&&l==="relate"){let c=ge.find(g=>g===t.get("lens")),h=dr.find(g=>g===t.get("view")),v=t.get("field");return{name:"relate",id:o,...c&&{lens:c},...h&&{view:h},...v&&{field:v}}}return lr}function P(r){switch(r.name){case"discover":return r.domain?`/?${new URLSearchParams({domain:r.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(r.id)}`;case"relate":{let n=new URLSearchParams({...r.lens&&{lens:r.lens},...r.view&&{view:r.view},...r.field&&{field:r.field}}).toString();return`/entity/${encodeURIComponent(r.id)}/relate${n&&`?${n}`}`}case"curate":return`/curate/${encodeURIComponent(r.id)}`;case"sync":return"/admin/sync";case"feed":return r.entity?`/admin/feed?${new URLSearchParams({entity:r.entity})}`:"/admin/feed"}}var Yr=r=>{let n=r?.erpl;return typeof n=="number"?n:void 0},Tt=class{constructor(n=window){this.win=n;this.listeners=new Set;this.confirmed=!1;this.onPopState=n=>{let e=Yr(n.state);if(this.undoing){let{then:c}=this.undoing;this.undoing=void 0,c?.();return}let t=this.address(),i=e===void 0?0:e-this.at,s=this.confirmed;this.confirmed=!1;let o=()=>{this.confirmed=!0,this.win.history.go(i)};!s&&this.blocks?.(t,()=>{i?this.undoing?this.undoing.then=o:o():this.navigate(t)})?i?(this.undoing={},this.win.history.go(-i)):this.write("pushState",++this.at,P(this.current)):(this.at=e??this.at,this.show(t))};this.current=this.address();let e=Yr(n.history.state);this.at=e??0,e===void 0&&this.write("replaceState",this.at),n.addEventListener("popstate",this.onPopState)}guard(n){this.blocks=n}write(n,e,t){let i={...this.win.history.state,erpl:e};this.win.history[n](i,"",t)}get route(){return this.current}navigate(n,{replace:e=!1}={}){e||(this.at+=1),this.write(e?"replaceState":"pushState",this.at,P(n)),this.show(n)}subscribe(n){return this.listeners.add(n),()=>this.listeners.delete(n)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return ts(this.win.location.pathname+this.win.location.search)}show(n){this.current=n;for(let e of this.listeners)e(n)}};var rs=/^(\d{4}-\d\d-\d\d)[ T](\d\d:\d\d(?::\d\d(?:\.\d+)?)?)Z?$/;function Pe(r){let n=rs.exec(r??"");if(!n)return null;let e=new Date(`${n[1]}T${n[2].slice(0,8)}Z`);return Number.isNaN(e.getTime())?null:e}var Ct=r=>String(r).padStart(2,"0");function ns(r){return new Intl.DateTimeFormat("en-GB",{timeZoneName:"short"}).formatToParts(r).find(e=>e.type==="timeZoneName")?.value??""}function lt(r){let n=Pe(r);return n?`${Ct(n.getHours())}:${Ct(n.getMinutes())} ${ns(n)}`:r??""}function ce(r){let n=Pe(r);return n?`${`${n.getFullYear()}-${Ct(n.getMonth()+1)}-${Ct(n.getDate())}`} ${lt(r)}`:r??""}function St(r,n){let e=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate()),t=Math.round((e(n)-e(r))/864e5);return t===0?"today":t===1?"yesterday":t>1&&t<=7?`${t} days ago`:new Date(e(r)).toISOString().slice(0,10)}function Qr(r){return["changed","added","removed","unchanged"].filter(e=>(r[e]??0)>0).map(e=>`${r[e]} ${e}`).join(" · ")||"No changes"}var is={uses:"uses",uses_iobj:"uses",unit_of:"Unit",exception_ref:"Exception aggregation reference",hcpr_input:"Input",reference:"Reference characteristic",noncumulative_flow:"Non-cumulative flow",trfn_lookup:"Lookup",lineage:"Data flow",xref:"Cross-reference","elem-provider":"Query provider",fk:"Foreign key"};function Xr(r){let n=r.replace(/[_-]+/g," ");return is[r]??n.charAt(0).toUpperCase()+n.slice(1)}var cr="erpl-navigate";function B(r,n){r.dispatchEvent(new CustomEvent(cr,{detail:{route:n},bubbles:!0,composed:!0}))}function I(r,n,e){n.button!==0||n.metaKey||n.ctrlKey||n.shiftKey||n.altKey||(n.preventDefault(),B(r,e))}var E=Symbol.for("erpl-adt-transport");var ss=["ABAP","DDIC","CDS","BW"],os=r=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${at`<path d=${r} />`}</svg>`,pr={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},te=class extends _{constructor(){super(...arguments);this.route={name:"discover"};this.failure="";this.request=0;this.onFocus=()=>void this.load()}connectedCallback(){super.connectedCallback(),window.addEventListener("focus",this.onFocus)}disconnectedCallback(){window.removeEventListener("focus",this.onFocus),super.disconnectedCallback()}updated(e){e.has("transport")&&(this.stats=void 0,this.types=void 0,this.failure=""),(e.has("transport")||e.has("route"))&&this.load()}async load(){let e=this.transport,t=++this.request;if(e)try{let[i,s]=await Promise.all([e.stats(),e.objectTypes()]);if(t!==this.request)return;this.stats=i,this.types=s,this.failure=""}catch(i){if(t!==this.request)return;this.failure=i instanceof Error?i.message:String(i)}}render(){let{route:e,stats:t}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${at`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:pr.discover,current:e.name==="entity"||e.name==="discover"&&!e.domain,count:t?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:pr.sync,current:e.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:pr.feed,current:e.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${ss.map(i=>{let s=this.count(i);return this.link({name:"discover",domain:i},i,{current:e.name==="discover"&&e.domain===i,count:s,empty:s===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(t=>t.domain===e).reduce((t,i)=>t+i.count,0)}link(e,t,i){return a`<a
      href=${P(e)}
      class=${i.empty?"empty":""}
      aria-current=${i.current?"page":d}
      @click=${s=>I(this,s,e)}
    >
      ${i.icon?os(i.icon):d}
      <span class="label">${t}</span>
      ${i.count===void 0?d:a`<span class="count">${i.count}</span>`}
      ${i.extra??d}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return d;let t=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${t} title=${t}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return d;let{systemSid:e,systemSids:t,schemaVersion:i,cacheSyncedAt:s}=this.stats,o=[e??(t.length>1?`${t.length} systems`:""),i?`schema v${i}`:"",s?`synced ${lt(s)}`:""].filter(Boolean);return o.length===0?d:a`<footer title=${s?ce(s):d}>${o.join(" · ")}</footer>`}};te.styles=[S,T`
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
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],te.prototype,"transport",2),p([y({attribute:!1})],te.prototype,"route",2),p([b()],te.prototype,"stats",2),p([b()],te.prototype,"types",2),p([b()],te.prototype,"failure",2),te=p([C("erpl-sidebar")],te);var dt="erpl-adt-ui.";function pt(r,n,e){return Math.round(Math.max(n,Math.min(r,e)))}function ct(r,n){try{return r(n??globalThis.localStorage)}catch{return}}function as(r,n){let e=ct(t=>t.getItem(dt+r),n);return e&&/^[1-9]\d{0,4}$/.test(e)?Number(e):void 0}var ls={ArrowLeft:"ArrowRight",ArrowRight:"ArrowLeft",ArrowDown:"ArrowUp"};function Zr(r,{shift:n,grows:e,size:t,min:i,max:s}){if(r==="Home")return i;if(r==="End")return pt(s,i,s);let o=n?50:10;if(r===e)return pt(t+o,i,s);if(r===ls[e])return pt(t-o,i,s)}var pe=class{constructor(n){this.spec=n;this.listeners=new Set;this.wanted=as(n.name),this.collapsed=ct(e=>e.getItem(`${dt}collapsed.${n.name}`))==="1"}subscribe(n){return this.listeners.add(n),()=>this.listeners.delete(n)}changed(){for(let n of this.listeners)n()}get min(){return this.spec.min}get max(){return Math.max(this.spec.min,Math.round(this.spec.max()))}get size(){let n=this.wanted??this.spec.initial;return n===void 0?void 0:pt(n,this.min,this.max)}set(n,e=!0){this.wanted=pt(n,this.min,this.max),e&&ct(t=>t.setItem(dt+this.spec.name,String(this.wanted))),this.changed()}reset(){this.wanted=void 0,ct(n=>n.removeItem(dt+this.spec.name)),this.collapse(!1)}collapse(n){this.collapsed=n;let e=`${dt}collapsed.${this.spec.name}`;ct(t=>n?t.setItem(e,"1"):t.removeItem(e)),this.changed()}};var Y=class extends _{constructor(){super(...arguments);this.label="";this.pane="before";this.collapsible="";this.dragging=!1}connectedCallback(){super.connectedCallback(),this.follow()}disconnectedCallback(){this.unsubscribe?.(),this.unsubscribe=void 0,super.disconnectedCallback()}willUpdate(e){e.has("panel")&&this.follow()}follow(){this.unsubscribe?.(),this.unsubscribe=this.panel?.subscribe(()=>this.requestUpdate())}get grows(){return this.pane==="above"?"ArrowDown":this.pane==="before"?"ArrowRight":"ArrowLeft"}current(){return this.panel?.size??this.now??this.panel?.min??0}at(e){return this.pane==="above"?e.clientY:e.clientX}down(e){if(e.button!==0||!this.panel)return;e.preventDefault(),e.currentTarget.setPointerCapture?.(e.pointerId);let i=this.panel.collapsed?this.panel.min:this.current();this.drag={pointer:e.pointerId,from:this.at(e),size:i,moved:!1},this.dragging=!0}move(e){let t=this.drag;if(!t||e.pointerId!==t.pointer||!this.panel)return;let i=this.at(e)-t.from;!i&&!t.moved||(t.moved=!0,this.panel.collapsed&&this.panel.collapse(!1),this.panel.set(t.size+(this.pane==="after"?-i:i),!1))}up(e){let t=this.drag;!t||e.pointerId!==t.pointer||(this.drag=void 0,this.dragging=!1,t.moved&&this.panel&&this.panel.set(this.current()))}key(e){let t=this.panel;if(!t||e.altKey||e.ctrlKey||e.metaKey)return;if(e.key==="Enter"){e.preventDefault(),t.reset();return}let i=Zr(e.key,{shift:e.shiftKey,grows:this.grows,size:this.current(),min:t.min,max:t.max});i!==void 0&&(e.preventDefault(),t.collapsed?t.collapse(!1):t.set(i))}renderToggle(e){if(!this.collapsible)return d;let t=`${e.collapsed?"Expand":"Collapse"} ${this.collapsible}`,i=this.pane==="before"!==e.collapsed;return a`<button type="button" aria-label=${t} title=${t} aria-expanded=${String(!e.collapsed)}
      @click=${()=>e.collapse(!e.collapsed)}>
      <svg viewBox="0 0 10 10" aria-hidden="true">${at`<path d=${i?"M6.5 1.5L3 5l3.5 3.5":"M3.5 1.5L7 5L3.5 8.5"} />`}</svg>
    </button>`}render(){let e=this.panel;if(!e)return d;this.toggleAttribute("data-collapsed",e.collapsed);let t=e.collapsed?0:this.current();return a`<div
        class="handle ${this.dragging?"dragging":""}"
        role="separator"
        tabindex="0"
        aria-orientation=${this.pane==="above"?"horizontal":"vertical"}
        aria-label=${this.label}
        aria-valuenow=${t}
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
      ${this.renderToggle(e)}`}};Y.styles=[S,T`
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
    `],p([y({attribute:!1})],Y.prototype,"panel",2),p([y()],Y.prototype,"label",2),p([y({reflect:!0})],Y.prototype,"pane",2),p([y()],Y.prototype,"collapsible",2),p([y({attribute:!1})],Y.prototype,"now",2),p([y({attribute:!1})],Y.prototype,"limit",2),p([b()],Y.prototype,"dragging",2),Y=p([C("erpl-splitter")],Y);var ue={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},Ue=r=>(...n)=>({_$litDirective$:r,values:n}),fe=class{constructor(n){}get _$AU(){return this._$AM._$AU}_$AT(n,e,t){this._$Ct=n,this._$AM=e,this._$Ci=t}_$AS(n,e){return this.update(n,e)}update(n,e){return this.render(...e)}};var{I:ds}=Kr,en=r=>r;var rn=r=>r.strings===void 0,tn=()=>document.createComment(""),Ve=(r,n,e)=>{let t=r._$AA.parentNode,i=n===void 0?r._$AB:n._$AA;if(e===void 0){let s=t.insertBefore(tn(),i),o=t.insertBefore(tn(),i);e=new ds(s,o,r,r.options)}else{let s=e._$AB.nextSibling,o=e._$AM,l=o!==r;if(l){let c;e._$AQ?.(r),e._$AM=r,e._$AP!==void 0&&(c=r._$AU)!==o._$AU&&e._$AP(c)}if(s!==i||l){let c=e._$AA;for(;c!==s;){let h=en(c).nextSibling;en(t).insertBefore(c,i),c=h}}}return e},ve=(r,n,e=r)=>(r._$AI(n,e),r),cs={},He=(r,n=cs)=>r._$AH=n,nn=r=>r._$AH,At=r=>{r._$AR(),r._$AA.remove()};var ur=Ue(class extends fe{constructor(r){if(super(r),r.type!==ue.PROPERTY&&r.type!==ue.ATTRIBUTE&&r.type!==ue.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!rn(r))throw Error("`live` bindings can only contain a single expression")}render(r){return r}update(r,[n]){if(n===V||n===d)return n;let e=r.element,t=r.name;if(r.type===ue.PROPERTY){if(n===e[t])return V}else if(r.type===ue.BOOLEAN_ATTRIBUTE){if(!!n===e.hasAttribute(t))return V}else if(r.type===ue.ATTRIBUTE&&e.getAttribute(t)===n+"")return V;return He(r),n}});var Rt="erpl-entity",be="erpl-title";function De(r,n,e){r.dispatchEvent(new CustomEvent(n,{detail:e,bubbles:!0,composed:!0}))}var ye=class extends _{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:d}
      </div>
      <slot name="actions"></slot>
    </div>`}};ye.styles=[S,T`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],p([y()],ye.prototype,"title",2),p([y()],ye.prototype,"subtitle",2),p([y({type:Boolean,reflect:!0})],ye.prototype,"entity",2),ye=p([C("erpl-page-header")],ye);var Je=class extends _{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};Je.styles=[S,T`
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
    `],p([y({reflect:!0})],Je.prototype,"kind",2),Je=p([C("erpl-pill")],Je);var Et=["Public","Internal","Confidential"],Ot=r=>Et.find(n=>n.toLowerCase()===r.toLowerCase())??r;var H=r=>r instanceof Error?r.message:String(r);var ps=["definition","owner","lob","confidentiality"],us=r=>({definition:r.bizDefinition??"",owner:r.bizOwner??"",lob:r.bizLob??"",confidentiality:Ot(r.bizConfidentiality??"")}),Q=class extends _{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error="";this.saved=!1;this.onUnload=e=>{this.dirty&&e.preventDefault()}}get dirty(){return!this.saved&&!!this.entity&&Object.keys(this.changes()).length>0}connectedCallback(){super.connectedCallback(),window.addEventListener("beforeunload",this.onUnload)}disconnectedCallback(){window.removeEventListener("beforeunload",this.onUnload),super.disconnectedCallback()}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:t}=this;if(this.entity=void 0,this.saved=!1,this.saving=!1,this.error="",!e||!t)return;let i=()=>e===this.transport&&t===this.entityId;try{let s=await e.getEntity(t);if(!i())return;s&&(this.initial=this.draft=us(s)),this.entity=s,s&&De(this,be,{title:s.technicalName})}catch(s){i()&&(this.error=H(s))}}changes(){let e={};for(let t of ps){let i=this.draft[t].trim();i!==this.initial[t].trim()&&(e[t]=i)}return e}back(){B(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:t,entityId:i}=this,s=this.changes();if(!(!t||this.saving||Object.keys(s).length===0)){this.saving=!0,this.error="";try{await t.annotate(i,s),i===this.entityId&&(this.saved=!0,this.back())}catch(o){i===this.entityId&&(this.error=`Save failed: ${H(o)}`)}finally{i===this.entityId&&(this.saving=!1)}}}edit(e){return t=>{this.draft={...this.draft,[e]:t.target.value}}}line(e,t){return a`<div>
      <label for=${e}>${t}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${ur(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,t=["",...Et,...e&&!Et.includes(e)?[e]:[]];return a`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit("confidentiality")}>
        ${t.map(i=>a`<option value=${i}>${i||"(unset)"}</option>`)}
      </select>
    </div>`}renderForm(){let e=Object.keys(this.changes()).length>0;return a`<form @submit=${this.save}>
      <fieldset class="panel" ?disabled=${this.saving}>
        <div>
          <label for="definition">Definition</label>
          <textarea
            id="definition"
            name="definition"
            rows="4"
            .value=${ur(this.draft.definition)}
            @input=${this.edit("definition")}
          ></textarea>
        </div>
        ${this.line("owner","Owner")} ${this.line("lob","Line of business")} ${this.renderSelect()}
      </fieldset>
      <div class="actions">
        ${e?a`<erpl-pill kind="warning">Unsaved changes</erpl-pill>`:d}
        <span class="spacer"></span>
        <button type="button" ?disabled=${this.saving} @click=${this.back}>Cancel</button>
        <button type="submit" class="primary" ?disabled=${!e||this.saving}>Save</button>
      </div>
    </form>`}render(){let{entity:e}=this,t=e?[e.domain,e.objectType,e.technicalName].join(" · "):"";return a`
      ${e?a`<erpl-page-header entity title=${e.displayName||e.technicalName} subtitle=${t}>
            </erpl-page-header>
            ${this.renderForm()}`:d}
      ${e===null?a`<p class="muted">Entity not found</p>`:d}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.transport&&this.entityId&&e===void 0&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};Q.styles=[S,T`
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
    `],p([y({attribute:"entity-id"})],Q.prototype,"entityId",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],Q.prototype,"transport",2),p([b()],Q.prototype,"entity",2),p([b()],Q.prototype,"initial",2),p([b()],Q.prototype,"draft",2),p([b()],Q.prototype,"saving",2),p([b()],Q.prototype,"error",2),Q=p([C("erpl-curate")],Q);var Nt=Ue(class extends fe{constructor(){super(...arguments),this.key=d}render(r,n){return this.key=r,n}update(r,[n,e]){return n!==this.key&&(He(r),this.key=n),e}});var sn=(r,n,e)=>{let t=new Map;for(let i=n;i<=e;i++)t.set(r[i],i);return t},on=Ue(class extends fe{constructor(r){if(super(r),r.type!==ue.CHILD)throw Error("repeat() can only be used in text expressions")}dt(r,n,e){let t;e===void 0?e=n:n!==void 0&&(t=n);let i=[],s=[],o=0;for(let l of r)i[o]=t?t(l,o):o,s[o]=e(l,o),o++;return{values:s,keys:i}}render(r,n,e){return this.dt(r,n,e).values}update(r,[n,e,t]){let i=nn(r),{values:s,keys:o}=this.dt(n,e,t);if(!Array.isArray(i))return this.ut=o,s;let l=this.ut??=[],c=[],h,v,g=0,f=i.length-1,x=0,$=s.length-1;for(;g<=f&&x<=$;)if(i[g]===null)g++;else if(i[f]===null)f--;else if(l[g]===o[x])c[x]=ve(i[g],s[x]),g++,x++;else if(l[f]===o[$])c[$]=ve(i[f],s[$]),f--,$--;else if(l[g]===o[$])c[$]=ve(i[g],s[$]),Ve(r,c[$+1],i[g]),g++,$--;else if(l[f]===o[x])c[x]=ve(i[f],s[x]),Ve(r,i[g],i[f]),f--,x++;else if(h===void 0&&(h=sn(o,x,$),v=sn(l,g,f)),h.has(l[g]))if(h.has(l[f])){let N=v.get(o[x]),ee=N!==void 0?i[N]:null;if(ee===null){let me=Ve(r,i[g]);ve(me,s[x]),c[x]=me}else c[x]=ve(ee,s[x]),Ve(r,i[g],ee),i[N]=null;x++}else At(i[f]),f--;else At(i[g]),g++;for(;x<=$;){let N=Ve(r,c[$+1]);ve(N,s[x]),c[x++]=N}for(;g<=f;){let N=i[g++];N!==null&&At(N)}return this.ut=o,He(r,c),V}});var re=class extends _{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let t=new Set(this.open);t.delete(e)||t.add(e),this.open=t}cells(e,t=""){return e.map((i,s)=>a`<div class="cell ${t}" style="flex-grow:${this.columns?.[s]??1}">${i}</div>`)}renderRow(e,t,i){let s=e.detail!==void 0&&e.detail!==null,o=s&&this.open.has(t),l=s?()=>this.toggle(t):e.onClick,c=h=>{h.target!==h.currentTarget||h.key!=="Enter"&&h.key!==" "||(h.preventDefault(),l?.())};return a`<div class="item">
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
    </div>`}render(){let e=this.rows.some(t=>t.detail!==void 0&&t.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${e?a`<span class="chevron"></span>`:d}
            ${this.cells(this.header.map(t=>t.toUpperCase()),"caps")}
          </div>`:d}
      ${on(this.rows,(t,i)=>t.id??`#${i}`,(t,i)=>this.renderRow(t,t.id??`#${i}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:d}
    `}};re.styles=[S,G,T`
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
    `],p([y({attribute:!1})],re.prototype,"header",2),p([y({attribute:!1})],re.prototype,"rows",2),p([y({attribute:!1})],re.prototype,"columns",2),p([y({attribute:"empty-text"})],re.prototype,"emptyText",2),p([b()],re.prototype,"open",2),re=p([C("erpl-divided-table")],re);var Ke=class extends _{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(e=>a`<dt class="muted">${e.label}</dt><dd class="${e.mono?"mono":""} ${e.multiline?"multiline":""}">${e.value??""}</dd>`)}
    </dl>`}};Ke.styles=[S,T`
      dl { display: grid; grid-template-columns: var(--kv-key-width, minmax(0, min(160px, 40%))) minmax(0, 1fr);
        margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: break-word; hyphens: auto; }
      dd.mono, dd .mono { overflow-wrap: anywhere; hyphens: manual; }
      .multiline { white-space: pre-wrap; }
    `],p([y({attribute:!1})],Ke.prototype,"entries",2),Ke=p([C("erpl-kv-table")],Ke);var we=r=>r.filter(n=>n.value!==null&&n.value!==void 0&&n.value!=="");function Pt(r,n){return r===null?null:r?n?`Yes (${n})`:"Yes":"No"}function mr(r){return r.constant!==null?`constant '${r.constant}'`:r.source??(r.isNull?"null":"")}function an(r){let n=Array.from({length:Math.max(r.leftFields.length,r.rightFields.length)},(t,i)=>`${r.leftFields[i]??"?"} = ${r.rightFields[i]??"?"}`).join(", "),e=Object.entries(r.properties).map(([t,i])=>`${t} ${i}`);return[n,...e].filter(Boolean).join(" · ")}function We(r,n){return r?n?a`${r} (${n})`:r:null}function ln(r,n){return[r.formula,r.constant!==null?`constant '${r.constant}'`:null,r.lookupObject!==null?a`${["lookup",r.lookupType].filter(Boolean).join(" ")} ${n(r.lookupObject)}`:null,[r.routineClass,r.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((t,i)=>a`${i?" · ":""}${t}`)}function dn(r){let n=r.language==="sqlscript"?"SQLScript":null;return[r.kind,[r.className,r.method].filter(Boolean).join("=>"),r.field,n].filter(Boolean).join(" · ")}function cn(r,{block:n,name:e}){let t=we([{label:"Type",value:r.type},{label:"Source",value:We(e(r.sourceName),r.sourceType),mono:!0},{label:"Source system",value:r.sourceSystem,mono:!0},{label:"Target",value:We(e(r.targetName),r.targetType),mono:!0},{label:"Update mode",value:r.updateMode},{label:"Semantic group",value:r.semanticGroup.join(", "),mono:!0},{label:"Filter routine",value:r.filterRoutine,mono:!0},...r.settings.map(([s,o])=>({label:s,value:o,mono:!0})),{label:"Program flow",value:r.flow.join(" → ")}]),i=r.filters.map((s,o)=>({id:`filter-${o}`,cells:[a`<span class="mono">${s.field}</span>`,a`<span class="mono">${s.condition}</span>`,s.selected?"Yes":""],detail:s.routine?a`<pre class="mono" style="margin:0;overflow-x:auto">${s.routine}</pre>`:void 0}));return[n("dtp","Data transfer process",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`),i.length?n("dtp-filters","Filters",a`<erpl-divided-table
          .header=${["Field","Selection","Selected"]}
          .columns=${[2,4,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}function pn(r,{block:n}){let e=we([{label:"Source system",value:r.sourceSystem,mono:!0},{label:"Type",value:r.type},{label:"Delta process",value:r.deltaProcess,mono:!0},{label:"Application component",value:r.applicationComponent,mono:!0},{label:"Adapter",value:r.adapter,mono:!0},...r.delta.map(([s,o])=>({label:s,value:o,mono:!0}))]),t=r.segments.map(s=>({id:s.id,cells:[a`<span class="mono">${s.id}</span>`,s.description,[s.psaVersion&&`PSA version ${s.psaVersion}`,(s.dateFrom||s.dateTo)&&`valid ${s.dateFrom??""} – ${s.dateTo??""}`,s.language&&`language ${s.language}`].filter(Boolean).join(" · ")]})),i=r.fields.map(s=>({id:s.name,cells:[a`<span class="mono">${s.name}</span>`,s.dataType,a`<span class="mono">${s.conversion}</span>`,s.transfer===null?"":s.transfer?"Yes":"No"]}));return[n("rsds","DataSource",a`<erpl-kv-table .entries=${e}></erpl-kv-table>`),t.length?n("segments","Segments",a`<erpl-divided-table
          .header=${["Segment","Description","Technical"]}
          .columns=${[1,2,4]}
          .rows=${t}
        ></erpl-divided-table>`):d,i.length?n("rsds-fields","Transfer and conversion",a`<erpl-divided-table
          .header=${["Field","Type","Conversion","Transfer"]}
          .columns=${[3,1,1,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}function un(r,{block:n,name:e}){let t=we([{label:"Starts",value:r.start},{label:"Repeats every",value:r.repeatsEvery}]),i=r.steps.map((s,o)=>{let l=[s.loadSource,s.loadTarget].some(Boolean);return{id:`step-${o}`,cells:[s.position??"",s.type,a`<span class="mono">${s.objects.length?s.objects.map((c,h)=>a`${h?", ":""}${e(c.name)}`):s.variant}${l?a` (${e(s.loadSource)} → ${e(s.loadTarget)})`:d}</span>`,a`<span class="mono">${s.afterSuccess.join(", ")}</span>${s.afterFailure.length?a` if failed: <span class="mono">${s.afterFailure.join(", ")}</span>`:d}`]}});return[t.length?n("chain","Process chain",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`):d,i.length?n("chain-steps","Steps",a`<erpl-divided-table
          .header=${["Order","Step","Runs","After"]}
          .columns=${[1,2,5,3]}
          .rows=${i}
        ></erpl-divided-table>`):d]}var ms={rows:"Rows",columns:"Columns",free:"Free"},hs={CharacteristicValue:"characteristic value",HierarchyNodes:"hierarchy nodes",Hierarchy:"hierarchy",Formula:"formula",Text:"text",SingleValue:"single value",SeveralSingleValues:"several single values",Interval:"interval",SelectionOption:"selection option",Optional:"optional",Mandatory:"mandatory",MandatoryWithInitial:"mandatory, initial allowed",UserEntry:"manual entry",SAPExit:"SAP exit",CustomerExit:"customer exit",ReplacementPath:"replacement path",Authorization:"authorization"},mn=(...r)=>r.filter(Boolean).map(n=>hs[n]??n).join(" · "),gs={good:"--success-dot",critical:"--warning-dot",bad:"--danger"},fs=({rank:r,severity:n,range:e})=>a`<div>
  <span aria-hidden="true" style="display:inline-block;width:8px;height:8px;margin-right:6px;border-radius:50%;
    background:var(${gs[n??""]??"--ink-subtle"})"></span>Level ${r??"?"}${n?` (${n})`:""}: ${e}</div>`,Ie=r=>a`<span class="mono">${r}</span>`,vs=(r,{name:n})=>({id:r.name,cells:[a`<div class="mono">${r.name}</div>${r.description?a`<div class="meta">${r.description}</div>`:d}`,Ie(n(r.infoObject)),mn(r.type,r.represents),mn(r.inputType,r.processing),Ie(r.defaults.join(", "))]});function hn(r,n){let{block:e,name:t}=n,i=(s,o,l,c,h)=>h.length?e(s,o,a`<erpl-divided-table
          .header=${l}
          .columns=${c}
          .rows=${h}
        ></erpl-divided-table>`):d;return[e("query","Query",a`<erpl-kv-table
      .entries=${r.infoProvider?[{label:"Provider",value:t(r.infoProvider),mono:!0}]:[]}
    ></erpl-kv-table>`),i("axes","Rows, columns, free characteristics",["Axis","Characteristic","Description"],[1,3,4],r.characteristics.map(s=>({id:`${s.axis}/${s.name}`,cells:[ms[s.axis],Ie(s.structure?s.name:t(s.name)),s.title]}))),i("filters","Filters and default values",["Characteristic","Selection","Kind"],[2,5,1],r.filters.map((s,o)=>({id:`${o}/${s.name}`,cells:[Ie(t(s.name)),Ie(s.condition),s.kind]}))),i("variables","Variables",["Variable","InfoObject","Type","Entry","Default"],[6,5,5,5,3],r.variables.map(s=>vs(s,n))),i("keyfigures","Key figures",["Key figure","Kind","Definition"],[6,3,10],r.keyFigures.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.name,s.kind,Ie(s.exception&&!s.definition?.includes("[exception")?`${s.definition??""} [exception: ${s.exception}]`:s.definition)]}))),i("conditions","Conditions",["Condition","Rule"],[3,5],r.conditions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.active?s.name:`${s.name} (inactive)`,Ie(s.rules.join("; "))]}))),i("exceptions","Exceptions",["Exception","Key figure","Alert levels"],[3,3,5],r.exceptions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.active?s.name:`${s.name} (inactive)`,s.keyFigures.join(", "),s.levels.map(fs)]})))]}var D=r=>typeof r=="object"&&r!==null&&!Array.isArray(r),k=r=>D(r)?r:null,w=r=>Array.isArray(r)?r.filter(D):[],m=r=>typeof r=="string"?r:null;function u(r){return typeof r=="string"?r===""?null:r:typeof r=="number"||typeof r=="boolean"?String(r):null}var L=r=>Array.isArray(r)?r.map(u).filter(n=>n!==null):[],A=r=>typeof r=="number"?Math.trunc(r):null,R=r=>typeof r=="boolean"?r:null,bs=new Set(["aq","id","sap","psa","dtp","ods","odp","sid","abap","hana","bw","ncum","url"]);function X(r){let e=r.replace(/([a-z0-9])([A-Z])/g,"$1 $2").split(/[\s_]+/).filter(Boolean).map(t=>bs.has(t.toLowerCase())?t.toUpperCase():t.toLowerCase()).join(" ");return e.charAt(0).toUpperCase()+e.slice(1)}var Dt=r=>r==="true"?"Yes":r==="false"?"No":r;var gn="bw_run_query",ys=1e3,ws=/^(U?(TINY|SMALL|BIG|HUGE)?INT(EGER)?|FLOAT|DOUBLE|DECIMAL.*)$/;function xs(r){return{columns:w(r.columns).map(n=>({name:u(n.name)??"",id:u(n.id)??"",numeric:ws.test(u(n.type)??"")})),rows:Array.isArray(r.rows)?r.rows.filter(Array.isArray):[],truncated:R(r.truncated)??!1}}var fn=r=>r.inputType?.startsWith("Mandatory")??!1,J=class extends _{constructor(){super(...arguments);this.query="";this.variables=[];this.typed=new Map;this.running=!1;this.failure="";this.request=0}willUpdate(e){e.has("query")&&(this.request++,this.typed=new Map,this.running=!1,this.failure="",this.result=void 0),e.has("transport")&&this.ask()}async ask(){this.live=void 0;let e=this.transport,t=[];try{t=await e?.toolArguments?.(gn)??[]}catch{}e===this.transport&&(this.live=t.length>0)}get inputs(){return this.variables.filter(e=>e.readyForInput)}value(e){return this.typed.get(e.name)??e.input}async run(e){if(e.preventDefault(),!this.transport||this.running)return;let t=this.inputs.flatMap(s=>this.value(s).split(";").map(o=>o.trim()).filter(Boolean).map(o=>`${s.name}=${o}`)),i=++this.request;this.running=!0,this.failure="",this.result=void 0;try{let s=await this.transport.callTool(gn,{query:this.query,variables:t.length?t:void 0,max_rows:ys});i===this.request&&(this.result=xs(s))}catch(s){i===this.request&&(this.failure=s instanceof Error?s.message:String(s))}i===this.request&&(this.running=!1)}field(e){return a`<label>
      <span><span class="mono">${e.name}</span>${fn(e)?a` <abbr title="mandatory">*</abbr>`:d}
        ${e.description?a`<span class="meta">${e.description}</span>`:d}</span>
      <input
        name=${e.name}
        ?required=${fn(e)&&e.inputType!=="MandatoryWithInitial"}
        placeholder=${e.represents==="Interval"?"low..high":""}
        .value=${this.value(e)}
        @input=${t=>{this.typed=new Map(this.typed).set(e.name,t.target.value)}}
      />
    </label>`}table(e){if(!e.rows.length)return a`<p class="muted" role="status">The query returned no data.</p>`;let t=A(e.rows.length)??0;return a`<p class="meta" role="status">
        ${e.truncated?`Showing the first ${t} rows.`:`${t} ${t===1?"row":"rows"}.`}
      </p>
      <div class="scroll">
        <table>
          <thead><tr>${e.columns.map(i=>a`<th class=${i.numeric?"numeric":""} title=${i.id||d}>${i.name}</th>`)}</tr></thead>
          <tbody>${e.rows.map(i=>a`<tr>${e.columns.map((s,o)=>a`<td class=${s.numeric?"numeric":""}>${i[o]??""}</td>`)}</tr>`)}</tbody>
        </table>
      </div>`}body(){return this.live===void 0?d:this.live?a`<form @submit=${e=>void this.run(e)}>
        ${this.inputs.map(e=>this.field(e))}
        ${this.inputs.length?a`<span class="meta">Values in SAP's internal format (date YYYYMMDD); several with “;”.</span>`:d}
        <button type="submit" ?disabled=${this.running}>${this.running?"Running…":"Run"}</button>
      </form>
      ${this.failure?a`<p role="alert">${this.failure}</p>`:d}
      ${this.result?this.table(this.result):d}`:a`<p class="muted">Not connected to SAP. Start
        <span class="mono">erpl-adt catalog webui --live</span> to run this query.</p>`}render(){return a`<section data-block="run-query">
      <erpl-section-label text="Run query"></erpl-section-label>
      ${this.body()}
    </section>`}};J.styles=[S,T`
      :host { display: block; margin-bottom: var(--space-section-gap); }
      erpl-section-label { display: block; padding-bottom: var(--space-xs); border-bottom: 1px solid var(--line);
        margin-bottom: var(--space-xs); }
      form { display: grid; gap: var(--space-xs); justify-items: start; }
      label { display: grid; grid-template-columns: minmax(12ch, 24ch) minmax(12ch, 32ch); gap: var(--space-sm);
        align-items: center; }
      input { height: 28px; padding: 0 var(--space-xs); border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); color: var(--ink); font: inherit; }
      button { height: 28px; padding: 0 var(--space-md, 16px); border: 1px solid var(--primary);
        border-radius: var(--radius-sm); background: var(--primary); color: var(--on-primary); font: inherit;
        cursor: pointer; }
      button:disabled { opacity: 0.6; cursor: progress; }
      [role='alert'] { color: var(--danger); white-space: pre-wrap; overflow-wrap: anywhere; }
      .scroll { max-height: 420px; overflow: auto; margin-top: var(--space-xs); }
      table { border-collapse: collapse; min-width: 100%; }
      th, td { padding: 4px var(--space-sm) 4px 0; border-bottom: 1px solid var(--line); text-align: left;
        white-space: nowrap; }
      th { position: sticky; top: 0; background: var(--canvas-bg); }
      .numeric { text-align: right; font-variant-numeric: tabular-nums; }
    `],p([y()],J.prototype,"query",2),p([y({attribute:!1})],J.prototype,"variables",2),p([y({attribute:!1})],J.prototype,"transport",2),p([b()],J.prototype,"live",2),p([b()],J.prototype,"typed",2),p([b()],J.prototype,"running",2),p([b()],J.prototype,"failure",2),p([b()],J.prototype,"result",2),J=p([C("erpl-bw-run-query")],J);var $s=new Set(["hcpr_input","lineage","field_mapping","xref","elem-provider"]);function vn(r){return $s.has(r.kind)||r.kind==="uses"&&r.fromObjectType!=="FUGR/FF"}function It(r,n,e){let t=r==="depends-on";return[...n.filter(i=>vn(i)!==t).map(i=>({edge:i,side:"to"})),...e.filter(i=>vn(i)===t).map(i=>({edge:i,side:"from"}))]}async function Ge(r){let n=await r(),e=[...n.edges];for(;n.nextCursor!==null;)n=await r(n.nextCursor),e.push(...n.edges);return e}var Mt=()=>({refs:new Map,inputs:new Map}),bn=500,ks=new Set(["lineage","xref","elem-provider"]);async function yn(r,n){let e=Mt(),{id:t,bw:i}=n,s=i&&(i.query||i.trfn||i.dtp);if(!i||!(i.infoObject||i.hcpr||s||i.chain||i.providerFields.length))return e;let o=async()=>{let c=await Ge(h=>r.edgesFrom(t,{maxResults:bn,cursor:h}));for(let h of c)h.resolution==="resolved"&&h.toTechnicalName&&e.refs.set(h.toTechnicalName,h.toId)},l=async()=>{let c=await Ge(h=>r.edgesTo(t,{maxResults:bn,cursor:h}));for(let h of c)h.fromTechnicalName&&(h.kind==="hcpr_input"?e.inputs.set(h.fromTechnicalName,h.fromId):s&&ks.has(h.kind)&&e.refs.set(h.fromTechnicalName,h.fromId))};return await Promise.allSettled([o(),i.hcpr||s?l():Promise.resolve()]),e}var _s=200,Ts=200;function Cs(r){let[n="",e]=r.split("@"),t=n.split(".").join(" › ");return e?`Attribute ${e} of ${t}`:`Element ${t}`}var Ss={NAV:"navigation",DIS:"display"},ne=class extends _{constructor(){super(...arguments);this.references=Mt();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:t}=this;if(this.references=Mt(),!e||!t)return;let i=await yn(t,e);e===this.entity&&t===this.transport&&(this.references=i)}name(e,t=this.references.refs){if(!e)return e;let i=t.get(e);if(!i)return e;let s={name:"entity",id:i};return a`<a href=${P(s)} @click=${o=>I(this,o,s)}>${e}</a>`}block(e,t,i){return a`<section data-block=${e}>
      <erpl-section-label .text=${t}></erpl-section-label>
      ${i}
    </section>`}unread(e){if(e.schemaComplete)return d;let t=Math.max(e.unknownPartsTotal,e.unknownParts.length),i=t?`${t} ${t===1?"part":"parts"} not read`:"Some parts not read",s=t-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${i} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul>${e.unknownParts.map(o=>a`<li>${Cs(o)} <span class="mono meta">${o}</span></li>`)}</ul>
            ${s>0?a`<p class="meta">… and ${s} more</p>`:d}`:d}
    </div>`}missing(e){let t=this.entity?.objectType,i=t==="TRFN"||t==="DTPA";return e.detailsUnavailable===null&&!(i&&!e.trfn&&!e.dtp)?d:this.block("unavailable","Definition",a`<p class="muted" role="note">
      ${e.detailsUnavailable===null?"No definition of this object was read, so its fields and rules are not shown.":`Details not available from this system: ${e.detailsUnavailable}`}
    </p>`)}infoObject(e){let t=e.stockCoverage,i=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),s=(h,v)=>({label:h,value:v&&this.name(v),mono:!0}),o=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:s("Reference characteristic",e.exceptionRefIobj),l=we([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},o,s("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},s("Inflow",e.inflowIobj),s("Outflow",e.outflowIobj),s("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:t?.periods},{label:"Stock coverage calculation",value:t?.calculationType},s("Stock key figure",t?.stockKeyfigure??null),s("Demand key figure",t?.demandKeyfigure??null),{label:"Time granularity",value:t?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((h,v)=>a`${v?", ":""}${this.name(h)}`):null,mono:!0},{label:"Master data",value:Pt(e.hasMasterData)},{label:"Texts",value:Pt(e.hasTexts,i)},{label:"Hierarchies",value:Pt(e.hasHierarchies,e.hierarchyTimeDependency)}]),c=e.attributes.map(h=>({id:h.name,cells:[a`<span class="mono">${this.name(h.name)}</span>`,[h.type&&(Ss[h.type]??h.type),h.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${h.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${l}></erpl-kv-table>`)}
      ${c.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${c}
          ></erpl-divided-table>`):d}
    `}nodes(e){let t=[...e.nodes];for(let{node:i}of e.inputs)t.some(s=>s.name===i)||t.push({name:i,type:null,isDefault:!1,joins:[]});return t.map(i=>{let s=e.inputs.filter(o=>o.node===i.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(e.mappings.filter(l=>l.node===i.name&&l.input===o.input).length)]}));return this.block(`node-${i.name}`,`${i.type??"node"} ${i.name}`,a`
        ${i.joins.map(o=>a`<p class="join mono">Join: ${an(o)}</p>`)}
        ${s.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${s}
            ></erpl-divided-table>`:d}
      `)})}mappings(e){if(!e.mappings.length)return d;let t=this.filter.trim().toLowerCase(),i=t?e.mappings.filter(c=>[c.target,mr(c),c.input,c.node].some(h=>h.toLowerCase().includes(t))):e.mappings,s=new Set(e.mappings.map(c=>c.node)).size>1,o=i.slice(0,_s).map(c=>({id:`${c.node}/${c.input}/${c.target}`,cells:[a`<span class="mono">${this.name(c.target)}</span>`,a`<span class="mono">← ${mr(c)}</span>`,a`<span class="mono muted">${c.input}</span>`,...s?[a`<span class="mono muted">${c.node}</span>`]:[]]})),l=i.length-o.length;return this.block("mappings","Mappings",a`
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
    `)}transformation(e){let t=we([{label:"Source",value:We(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:We(this.name(e.targetName),e.targetType),mono:!0}]),i=e.rules.map((o,l)=>({id:`rule-${l}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${ln(o,c=>this.name(c))}</span>`]})),s=e.routines.map((o,l)=>({id:`routine-${l}`,cells:[a`<span class="mono">${dn(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`)}
      ${i.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${i}
          ></erpl-divided-table>`):d}
      ${s.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${s}></erpl-divided-table>`):d}
    `}providerFields(e){if(!e.providerFields.length||this.viewed(e))return d;let t=e.providerFields.slice(0,Ts).map((s,o)=>({id:`field-${o}`,cells:[a`<span class="mono">${s.name}</span>`,a`<span class="mono">${this.name(s.infoObject)}</span>`,a`<span class="mono">${s.dimension}</span>`,[s.role?.replaceAll("_"," "),s.aggregation].filter(Boolean).join(" · ")]})),i=e.providerFields.length-t.length;return this.block("fields","Provider fields",a`
      <erpl-divided-table .header=${["Field","InfoObject","Dimension","Role"]} .columns=${[2,2,2,2]}
        .rows=${t}></erpl-divided-table>
      ${i>0?a`<p class="meta">${i} more — <span class="mono">erpl-adt catalog get</span> shows all.</p>`:d}
    `)}viewed(e){return!!(e.infoObject||e.adso||e.hcpr||e.trfn||e.query||e.dtp||e.rsds||e.chain)}other(e){if(this.viewed(e))return d;let t=Object.keys(e.raw).filter(i=>i!=="schema_complete"&&i!=="details_unavailable"&&!i.startsWith("unknown_parts")&&!(i==="provider_fields"&&e.providerFields.length));return t.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${t.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):d}render(){let e=this.entity?.bw;if(!e)return d;let t=e.adso?we([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[],i={block:(s,o,l)=>this.block(s,o,l),name:s=>this.name(s)};return a`
      ${this.missing(e)}
      ${this.unread(e)}
      ${e.query&&this.entity?.objectType==="ELEM"?a`<erpl-bw-run-query
            query=${this.entity.technicalName}
            .variables=${e.query.variables}
            .transport=${this.transport}
          ></erpl-bw-run-query>`:d}
      ${e.query?hn(e.query,i):d}
      ${e.dtp?cn(e.dtp,i):d}
      ${e.rsds?pn(e.rsds,i):d}
      ${e.chain?un(e.chain,i):d}
      ${e.infoObject?this.infoObject(e.infoObject):d}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`):d}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:d}
      ${e.trfn?this.transformation(e.trfn):d}
      ${this.providerFields(e)}
      ${this.other(e)}
    `}};ne.styles=[S,T`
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
    `],p([y({attribute:!1})],ne.prototype,"entity",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],ne.prototype,"transport",2),p([b()],ne.prototype,"references",2),p([b()],ne.prototype,"filter",2),p([b()],ne.prototype,"showUnread",2),ne=p([C("erpl-bw-section")],ne);function hr(r){let n=r.objectType.split("/")[0];return n==="ADSO"?"adso":n==="IOBJ"?["KYF","UNI"].includes(r.objectSubtype??"")?null:"infoobject":n==="RSDS"?"datasource":n==="TABL"||n==="DDLS"||n==="VIEW"?"table":null}function wn(r){let n=w(r.columns).map(e=>({name:m(e.name)??"",description:m(e.description),key:R(e.key)??!1}));return{table:m(r.table)??"",what:m(r.what)??"",system:m(r.system),columns:n,rows:(Array.isArray(r.rows)?r.rows:[]).filter(Array.isArray).map(e=>e.map(t=>D(t)?JSON.stringify(t):String(t??""))),totalRows:A(r.total_rows),limitReached:R(r.limit_reached)??!1,notes:L(r.notes)}}var xn="adt_data_preview",As=[10,100,500,1e3],Rs={adso:[["","Active data"],["inbound","Inbound data"],["changelog","Change log"]],infoobject:[["","Attributes"],["time-dependent","Time-dependent"],["texts","Texts"]]},K=class extends _{constructor(){super(...arguments);this.loading=!1;this.failure="";this.rowCount=100;this.selected="";this.request=0}willUpdate(e){!(e.has("entity")&&e.get("entity")?.id!==this.entity?.id)&&!e.has("transport")||(this.request+=1,this.data=void 0,this.failure="",this.loading=!1,this.selected="",this.check())}async check(){this.available=void 0;let e=this.transport,t=[];try{t=await e?.toolArguments?.(xn)??[]}catch{}e===this.transport&&(this.available=t.length>0)}async load(){let e=this.entity,t=e&&hr(e);if(!e||!t||!this.transport)return;let i=++this.request;this.loading=!0,this.failure="";try{let s=await this.transport.callTool(xn,{object:e.technicalName,object_type:t,part:(t==="datasource"?e.bw?.rsds?.sourceSystem:this.selected)||void 0,rows:this.rowCount,format:"json"});if(i!==this.request)return;this.data=wn(s)}catch(s){if(i!==this.request)return;this.data=void 0,this.failure=H(s)}this.loading=!1}choose(e,t){t(e.target.value),(this.data||this.failure||this.loading)&&this.load()}renderBar(e){let t=Rs[e];return a`<div class="bar">
      ${t?a`<select aria-label="Which data" @change=${i=>this.choose(i,s=>this.selected=s)}>
            ${t.map(([i,s])=>a`<option value=${i} ?selected=${i===this.selected}>${s}</option>`)}
          </select>`:d}
      <select aria-label="Rows" @change=${i=>this.choose(i,s=>this.rowCount=Number(s))}>
        ${As.map(i=>a`<option value=${i} ?selected=${i===this.rowCount}>${i} rows</option>`)}
      </select>
      <button ?disabled=${this.loading} @click=${()=>void this.load()}>
        ${this.data||this.failure?"Refresh":"Load preview"}
      </button>
      ${this.loading?a`<span class="muted" role="status">Reading from SAP…</span>`:d}
    </div>`}renderData(e){let t=`${e.rows.length} ${e.rows.length===1?"row":"rows"}`;return a`<p class="meta">
        ${t} from <span class="mono">${e.table}</span> (${e.what})${e.limitReached?", the limit: there may be more":""}${e.system?` · live from ${e.system}`:""}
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
          </div>`}`}render(){let e=this.entity&&hr(this.entity);return e?a`<section>
      <erpl-section-label text="Data preview"></erpl-section-label>
      ${this.available===void 0?d:this.available?a`${this.renderBar(e)}
              ${this.failure?a`<p role="alert">Could not read the data: ${this.failure}</p>`:d}
              ${this.data?this.renderData(this.data):d}`:a`<p class="muted">Data preview needs a live SAP connection. Start the server with
              <span class="mono">erpl-adt catalog webui &lt;catalog&gt; --live</span> and your connection
              flags or profile.</p>`}
    </section>`:d}};K.styles=[S,G,T`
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
    `],p([y({attribute:!1})],K.prototype,"entity",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],K.prototype,"transport",2),p([b()],K.prototype,"available",2),p([b()],K.prototype,"loading",2),p([b()],K.prototype,"failure",2),p([b()],K.prototype,"data",2),p([b()],K.prototype,"rowCount",2),p([b()],K.prototype,"selected",2),K=p([C("erpl-data-preview")],K);var Es=7;function kn(r,n){let e=Pe(r.extractedAt);return[r.domain,r.objectType,r.technicalName,e&&`extracted ${St(e,n)}`].filter(Boolean).join(" · ")}function _n(r,n){if(r.bw&&(!r.bw.schemaComplete||r.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(r.isCurated)return{kind:"success",label:"Curated"};let e=Pe(r.extractedAt),t=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate());return e&&(t(n)-t(e))/864e5>Es?{kind:"neutral",label:"Stale"}:null}var Tn=r=>r.filter(n=>!!n.value);function Cn(r){return Tn([{label:"Definition",value:r.bizDefinition,multiline:!0},{label:"Owner",value:r.bizOwner},{label:"Line of business",value:r.bizLob},{label:"Confidentiality",value:r.bizConfidentiality&&Ot(r.bizConfidentiality)},{label:"Curated by",value:r.bizCuratedBy},{label:"Curated at",value:ce(r.bizCuratedAt)}])}function Sn(r){if(!r.dataType)return"";let n=r.notes?.precision,e=r.length??(typeof n=="number"?n:null);return e===null?r.dataType:`${r.dataType}(${r.decimals?`${e},${r.decimals}`:e})`}function Os(r){return D(r)?[[r.low,r.high].filter(e=>e!==void 0&&e!=="").join(" – "),r.text].filter(Boolean).join(" "):String(r)}var Ns=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function Ps(r){return r.annotations?r.annotations.map(String):Object.entries(r.notes??{}).filter(([n,e])=>!Ns.has(n)&&!(n==="info_object"&&e===r.name)).map(([n,e])=>`${n}: ${typeof e=="object"?JSON.stringify(e):e}`)}var $n=r=>r.length?a`${r.map(n=>a`<div>${n}</div>`)}`:null;function An(r){return Tn([{label:"Check table",value:r.checkTable,mono:!0},{label:"Fixed values",value:$n((r.fixedValues??[]).map(Os))},{label:"Aggregation",value:r.aggregation},{label:"Unit",value:r.unit,mono:!0},{label:"Exception aggregation",value:r.exceptionAggregation},{label:"Non-cumulative",value:r.nonCumulative?"Yes":null},{label:"Formula",value:r.formula,mono:!0},{label:"Source expression",value:r.sourceExpression,mono:!0},{label:"Annotations",value:$n(Ps(r)),mono:!0}])}var Z=class extends _{constructor(){super(...arguments);this.entityId="";this.readOnly=!1;this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let t=this.renderRoot.querySelector(".more");t&&!e.composedPath().includes(t)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let t=await this.transport.getEntity(this.entityId);if(e!==this.request)return;this.entity=t,De(this,Rt,{id:this.entityId,entity:t}),De(this,be,{title:t?t.technicalName:"Not found"})}catch(t){e===this.request&&(this.failure=t instanceof Error?t.message:String(t))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,t){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,B(this,t)}}>${e}</button>`}link(e,t,i=""){return a`<a class=${i} href=${P(e)}
      @click=${s=>I(this,s,e)}>${t}</a>`}renderHeader(e,t){let i=_n(e,t);return a`<header>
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
      <div class="subtitle mono">${kn(e,t)}</div>
    </header>`}renderContext(e){let t=Cn(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${t.length?a`<erpl-kv-table .entries=${t}></erpl-kv-table>`:a`<p class="muted">Not curated yet${this.readOnly?d:a` · ${this.link({name:"curate",id:e.id},"Add business context")}`}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return d;if(e.bw?.query?.characteristics.length)return d;let t=e.fields.some(c=>c.role),i=e.fields.some(c=>c.dataType),s=e.fields.some(c=>c.description),o=(...c)=>c.filter(([h])=>h).map(([,h])=>h),l=e.fields.map(c=>{let h=An(c);return{id:c.name,cells:o([!0,a`<span class="mono">${c.name}</span>${c.isKey?a` <span class="meta">key</span>`:d}`],[t,c.role?.replace(/_/g," ")??""],[i,a`<span class="mono">${Sn(c)}</span>`],[s,c.description??""]),detail:h.length?a`<erpl-kv-table .entries=${h}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${Nt(e.id,a`<erpl-divided-table
          .header=${o([!0,"Name"],[t,"Role"],[i,"Type"],[s,"Description"])}
          .columns=${o([!0,3],[t,2],[i,2],[s,4])} .rows=${l}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.entity;if(e===void 0)return a`<p class="note">Loading…</p>`;if(e===null)return a`<div class="note">
        <p>This entity is not in the catalog.</p>
        <p>It may not have been synced, or the link is from another catalog.</p>
        <slot name="missing"></slot>
      </div>`;let t=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(e,t)} ${this.renderContext(e)}
      ${e.bw?a`<erpl-bw-section .entity=${e} .transport=${this.transport}></erpl-bw-section>`:d}
      ${this.renderFields(e)}
      ${this.readOnly?d:a`<erpl-data-preview .entity=${e} .transport=${this.transport}></erpl-data-preview>`}
    </div>`}};Z.styles=[S,T`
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
    `],p([y({attribute:"entity-id"})],Z.prototype,"entityId",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],Z.prototype,"transport",2),p([y({attribute:"read-only",type:Boolean})],Z.prototype,"readOnly",2),p([y({attribute:!1})],Z.prototype,"now",2),p([b()],Z.prototype,"entity",2),p([b()],Z.prototype,"failure",2),p([b()],Z.prototype,"menuOpen",2),Z=p([C("erpl-entity-page")],Z);var Me=new Set(["ELEM","IOBJ"]),fr=[{code:"ADSO",meaning:"DataStore object (advanced): a BW table that stores data."},{code:"HCPR",meaning:"CompositeProvider: a view that unions or joins other providers."},{code:"MPRO",meaning:"MultiProvider: the older form of a CompositeProvider."},{code:"CUBE",meaning:"InfoCube: an older, star-schema data store."},{code:"IOBJ",meaning:"InfoObject: a characteristic or key figure that fields are built from."},{code:"IOBJ CHA",meaning:"Characteristic: what data is broken down by, e.g. customer."},{code:"IOBJ KYF",meaning:"Key figure: what is measured, e.g. revenue."},{code:"ELEM",meaning:"Query element: a query or one of its reusable parts."},{code:"REP",meaning:"Query (report) on a provider."},{code:"RKF",meaning:"Restricted key figure: a key figure limited to some values."},{code:"CKF",meaning:"Calculated key figure: a key figure computed by a formula."},{code:"RSDS",meaning:"DataSource: data as it arrives from a source system."},{code:"TRFN",meaning:"Transformation: the field mapping and rules of a load."},{code:"DTPA",meaning:"Data transfer process: the job that moves data from a source to a target."},{code:"RSPC",meaning:"Process chain: the jobs of a load in their order, and what starts them."}];function Ye(r,n){return r==="ELEM"&&n?n:r==="IOBJ"&&n?`IOBJ ${n}`:r}var Ds={ELEM:"Query elements"},Rn={ELEM:{REP:"Queries",CKF:"Calculated key figures",RKF:"Restricted key figures",STR:"Structures",VAR:"Variables",FILT:"Filters",SOB:"Selection objects"}},En=r=>Ds[r]??r;function On(r,n,e){let t=Object.keys(Rn[r]??{}),i=s=>t.includes(s)?t.indexOf(s):t.length;return i(n)-i(e)||n.localeCompare(e)}var Nn=(r,n)=>Rn[r]?.[n]??null,Pn=r=>fr.find(n=>n.code===r)?.meaning??"";function vr(r){let n=r.replace(/^(DTP|TR)_/,"");return n.length>=24&&/^[0-9A-Z]+$/.test(n)&&/\d/.test(n)}function ie(r,n){let e=!!n&&n!==r;return e&&vr(r)?{title:n,detail:r,mono:!1}:{title:r,detail:e?n:"",mono:!0}}var Is=500,gr=new WeakMap;function Dn(r,n){let e=gr.get(r);if(!e){gr.set(r,e=new Map);let i=r.onInvalidate?.(()=>(gr.delete(r),i?.()))}let t=e.get(n);return t||(t=(async()=>{let i=new Map,s;do{let o=await r.search("",{objectType:n,maxResults:Is,cursor:s});for(let{entity:l}of o.hits)l.objectSubtype&&i.set(l.id,l.objectSubtype);s=o.hasMore?o.nextCursor??void 0:void 0}while(s!==void 0);return i})().catch(()=>(e.delete(n),new Map)),e.set(n,t)),t}var xe=class{constructor(n,e){this.host=n;this.panels=e;this.stop=[];n.addController(this)}hostConnected(){let n=()=>this.host.requestUpdate();if(window.addEventListener("resize",n),this.stop=[...this.panels.map(e=>e.subscribe(n)),()=>window.removeEventListener("resize",n)],typeof ResizeObserver<"u"){let e=new ResizeObserver(n);e.observe(this.host),this.stop.push(()=>e.disconnect())}}hostDisconnected(){for(let n of this.stop)n();this.stop=[]}};var Mn="http://www.w3.org/2000/svg",In="http://www.w3.org/1999/xlink",Ms=new Set(["svg","g","defs","desc","title","rect","circle","ellipse","line","polyline","polygon","path","text","tspan","marker","linearGradient","radialGradient","stop","clipPath","pattern","mask"]),Ln=r=>new Set(r.split(" ")),Ls=Ln("id class role x y x1 y1 x2 y2 dx dy cx cy r rx ry width height viewbox preserveaspectratio d points transform fill fill-opacity fill-rule stroke stroke-width stroke-opacity stroke-dasharray stroke-dashoffset stroke-linecap stroke-linejoin stroke-miterlimit paint-order opacity color visibility display pointer-events font-family font-size font-weight font-style letter-spacing text-anchor dominant-baseline alignment-baseline marker-start marker-mid marker-end markerwidth markerheight markerunits refx refy orient offset stop-color stop-opacity gradientunits gradienttransform patternunits patterncontentunits patterntransform clip-path clip-rule clippathunits mask maskunits maskcontentunits vector-effect style href"),js=Ln("fill fill-opacity stroke stroke-width stroke-opacity stroke-dasharray stroke-linecap stroke-linejoin opacity color font-family font-size font-weight font-style letter-spacing text-anchor dominant-baseline pointer-events stop-color stop-opacity"),Bs=r=>!r.includes("\\")&&!/image-set|image\s*\(|cross-fade|url\s*\((?!\s*["']?\s*#)/i.test(r),Fs=r=>r.split(";").filter(n=>js.has(n.split(":")[0].trim().toLowerCase())).join(";").trim();function zs(r){let n=r.localName.toLowerCase(),e=r.value;return r.name==="xmlns"||/^(xmlns|xml):/.test(r.name)||!Ls.has(n)&&!/^(data|aria)-/.test(n)||!Bs(e)?null:n==="href"?e.trim().startsWith("#")?e:null:n==="style"?Fs(e)||null:e}function jn(r){let n=document.createElementNS(Mn,r.localName);for(let e of r.attributes){let t=zs(e);t!==null&&(e.namespaceURI===In?n.setAttributeNS(In,e.name,t):e.name.includes(":")||n.setAttribute(e.name,t))}for(let e of r.childNodes)e.nodeType===Node.TEXT_NODE?n.append(e.textContent??""):e.nodeType===Node.ELEMENT_NODE&&Bn(e)&&n.append(jn(e));return n}var Bn=r=>(r.namespaceURI===Mn||r.namespaceURI===null)&&Ms.has(r.localName);function Lt(r){let n=new DOMParser().parseFromString(r,"image/svg+xml"),e=n.documentElement;return!e||e.localName!=="svg"||!Bn(e)||n.getElementsByTagName("parsererror").length?null:jn(e)}var Fn=r=>Object.entries(k(r)??{}).flatMap(([n,e])=>{let t=u(e);return t===null?[]:[[n,t]]});function qs(r){let n=u(r.low),e=u(r.high),t=[n,e].filter(Boolean).join(" – "),i=[u(r.op),t].filter(Boolean).join(" ");return{field:u(r.field)??u(r.name)??"",condition:i&&`${R(r.excluding)?"not ":""}${i}`,selected:R(r.selected)??!1,routine:u(r.routine)}}function zn(r){let n=k(r.dtp_settings);return n?{type:u(n.dtp_type),sourceName:u(n.source_name),sourceType:u(n.source_type),sourceSystem:u(n.source_system),targetName:u(n.target_name),targetType:u(n.target_type),updateMode:u(n.request_selection_mode),semanticGroup:L(n.semantic_groups),filterRoutine:u(n.filter_routine),settings:[n.extraction,n.execution,n.runtime,n.error_handling,n.dtp_execution,n.settings].flatMap(Fn).map(([e,t])=>[X(e),Dt(t)]),flow:w(k(n.definition)?.program_flow).map(e=>u(e.name)??u(e.id)??"").filter(Boolean),filters:w(r.dtp_filters).sort((e,t)=>(A(e.ordinal)??0)-(A(t.ordinal)??0)).map(qs)}:null}var Us={true:"Yes",false:"No"},Vs={real_time:"Real-time delta",gen_delta_field:"Generic delta field",gen_delta_type:"Generic delta type",decimal_character:"Decimal character"},Hs=new Map([["D","Transaction data"],["TRAN","Transaction data"],["ATTR","Master data attributes"],["TEXT","Texts"],["HIER","Hierarchies"]]),Js=new Map([["ASCIICONV","Text file"]]),br=(r,n)=>r&&n.has(r)?`${n.get(r)} (${r})`:r,Ks=r=>r.replace(/^#\/\/\/[^/]*\//,"");function qn(r){let n=k(r.rsds_settings);if(!n)return null;let e=k(n.adapter),t=k(n.delta),i=w(e?.generic_property).map(s=>`${u(s.attribute)}=${u(s.value)??""}`);return{sourceSystem:u(n.source_system),type:br(u(n.rsds_type),Hs),deltaProcess:u(n.delta_process),applicationComponent:u(n.application_component),adapter:e&&([br(u(e.name)??u(e.kind),Js),...i].filter(Boolean).join(" · ")||null),delta:[t?.properties,t?.generic_delta,t?.conversion].flatMap(Fn).filter(([s,o])=>!(s==="delta"&&o===n.delta_process)).map(([s,o])=>[Vs[s]??X(s),Us[o]??Ks(o)]),segments:w(n.segments).map(s=>({id:u(s.id)??"",description:u(s.description),psaVersion:u(k(s.technical_segment_info)?.psa_version),dateFrom:u(s.date_from_field),dateTo:u(s.date_to_field),language:u(s.language_field)})),fields:w(r.rsds_fields).map(s=>({name:u(s.name)??"",dataType:u(s.data_type),conversion:u(s.conversion_routine),transfer:R(s.transfer)}))}}var Ws=new Map([["TRIGGER","Start"],["DTP_LOAD","Data transfer"],["CHAIN","Process chain"],["ADSOACT","Activate data"],["ODSACTIVAT","Activate data"],["DROPCUBE","Delete contents"],["ABAP","ABAP program"],["ATTRIBCHAN","Activate master data"],["LOADING","InfoPackage"],["AND","All of"],["OR","Each of"],["EXOR","First of"]]);function Gs(r){let n=[u(r.start_date),u(r.start_time)].filter(Boolean).join(" ");switch(u(r.start_type)){case"by_chain_or_program":return"By another chain or a program";case"event":return`Event ${u(r.start_event)??""}`.trim();case"immediate":return"Immediately when scheduled";case"scheduled":return n?`Scheduled from ${n}`:"Scheduled";default:return u(r.start_type)}}function Un(r){let n=k(r.chain_settings);if(!n)return null;let e=t=>w(t).map(i=>u(i.variant)??"").filter(Boolean);return{start:Gs(n),repeatsEvery:u(n.repeats_every),steps:w(r.chain_steps).sort((t,i)=>(A(t.ordinal)??0)-(A(i.ordinal)??0)).map(t=>({position:A(t.position),type:br(u(t.step_type),Ws)??"",variant:u(t.variant)??"",objects:w(t.objects).map(i=>({name:u(i.name)??"",type:u(i.type)})),loadSource:u(t.load_source),loadTarget:u(t.load_target),afterSuccess:e(t.after_success),afterFailure:e(t.after_failure)}))}}var Vn=["rows","columns","free"],Jn={Equal:"=",NotEqual:"<>",GreaterThan:">",GreaterEqual:">=",LessThan:"<",LessEqual:"<=",TopN:"top",BottomN:"bottom",TopPercent:"top %",BottomPercent:"bottom %"},Qe=r=>u(k(r.description)?.value);function wr(r){return[...w(r.members),...w(r.child_members)].flatMap(n=>[n,...wr(n)])}function Ys(r){let n=e=>{let t=u(k(r[`${e}_value`])?.value);if(t===null)return null;let i=u(r[`${e}_value_desc`]);return i&&i!==t?`${t} (${i})`:t};return[n("from"),n("to")].filter(Boolean).join(" – ")}function Kn(r){let n=u(r.operator)??"Equal",e=Ys(r),t=n==="Between"?"":Jn[n]??n;return`${R(r.exclude)?"not ":""}${[t,e].filter(Boolean).join(" ")}`}function Qs(r){return w(k(r.default_values)?.selections).flatMap(e=>w(e.tokens).map(Kn))}function Xs(r){let n=w(k(r.default_values)?.selections),e=t=>{let i=k(t);return u(i?.type)==="Value"?u(i?.value):null};return n.flatMap(t=>w(t.tokens)).flatMap(t=>{if(R(t.exclude))return[];let i=u(t.operator)??"Equal",s=e(t.from_value);if(!s)return[];if(i==="Equal")return[s];let o=e(t.to_value);return i==="Between"&&o?[`${s}..${o}`]:[]}).join(";")}function Zs(r,n){let e=u(k(r.first_member)?.member),t=A(r.alert_level);return[e&&n.get(e),Kn(r),t===null?null:`(alert ${t})`].filter(Boolean).join(" ")}function eo(r,n){return w(r.conditions).map((e,t)=>({name:Qe(e)??`Condition ${t+1}`,active:R(e.active)??!0,rules:w(e.tokens).map(i=>Zs(i,n))}))}var yr=["good","critical","bad"];function Hn(r,n,e){let[t,i]=[n,e].map(s=>s==="#"?null:s);return r==="Between"?t&&i?`${t} to ${i}`:t?`from ${t}`:`up to ${i??""}`:`${Jn[r??"Equal"]??r} ${t??""}`.trim()}function to(r){let n=/^([a-z]+)([1-3])$/i.exec(u(r)??""),e=n?yr.indexOf(n[1].toLowerCase()):-1;if(n&&e>=0)return{rank:e*3+Number(n[2]),severity:yr[e]};let t=A(r);return{rank:t,severity:t===null?null:yr[Math.floor((t-1)/3)]??null}}function ro(r,n,e){return Array.isArray(r.exceptions)?w(r.exceptions).map((t,i)=>({name:u(t.description)??`Exception ${i+1}`,active:R(t.active)??!0,keyFigures:w(t.key_figures).map(s=>u(s.name)??u(s.key_figure)??u(s.id)??""),levels:w(t.levels).map(s=>({rank:A(s.rank),severity:u(s.severity),range:Hn(u(s.operator),u(s.low),u(s.high))}))})):w(n.exceptions).map((t,i)=>{let s=w(t.tokens),o=[k(t.defined_cell_first_struc),...s.map(l=>k(l.first_member))].map(l=>e.get(u(l?.member)??"")).filter(l=>!!l);return{name:Qe(t)??`Exception ${i+1}`,active:R(t.active)??!0,keyFigures:[...new Set(o)],levels:s.map(l=>({...to(l.alert_level),range:Hn(u(l.operator),u(k(l.from_value)?.value),u(k(l.to_value)?.value))}))}})}function Wn(r){if(!Array.isArray(r.query_components))return null;let n=w(r.query_components).sort((f,x)=>(A(f.ordinal)??0)-(A(x.ordinal)??0)),e=k(n.find(f=>f.role==="component")?.definition)??{},t=k(e.main_component)??{},i=w(e.sub_components),s=f=>u(f.component_type)??"",o=new Map,l=new Map;for(let f of Vn)for(let x of w(t[f])){let $=u(x.info_object_name);$&&o.set(`${f}/${$}`,x);for(let N of wr(x)){let ee=u(N.id),me=Qe(N);ee&&me&&l.set(ee,me)}}let c=Vn.flatMap(f=>n.filter(x=>x.role===f).map(x=>{let $=u(x.name)??"",N=o.get(`${f}/${$}`),ee=N?.kind==="CustomDimension",me=N&&ee?wr(N).map(Qe).filter(Boolean).join(", "):"",Er=N?Qe(N):null;return{axis:f,name:$,structure:ee,title:me?[Er,me].filter(Boolean).join(": "):Er}})),h=n.filter(f=>f.role==="filter"&&u(f.formula)!==null).map(f=>({name:u(f.name)??"",condition:u(f.formula),kind:k(f.attributes)?.usageType==="asFilter"?"Fixed":"Default"})),v=n.filter(f=>s(f)==="VARIABLE").map(f=>{let x=u(f.name)??"",$=i.find(N=>N.technical_name===x)??{};return{name:x,description:Qe($),infoObject:u($.info_object)??u(k(f.attributes)?.infoObject),type:u($.type),represents:u($.represents),inputType:u($.input_type),processing:u($.proc_type),defaults:Qs($),readyForInput:R($.ready_for_input)??!1,input:Xs($)}}),g=n.filter(f=>s(f)==="RESTRICTEDMEASURE"||s(f)==="CALCULATEDMEASURE"||(f.role==="member"||f.role==="definition")&&(s(f)==="selection"||s(f)==="formula")).map(f=>{let x=u(f.formula),$=s(f)==="RESTRICTEDMEASURE"||s(f)==="selection"&&(Array.isArray(f.restrictions)||!!x?.includes(" WHERE ")),N=u(f.exception_aggregation),ee=u(f.exception_ref_iobj);return{name:u(f.name)??"",kind:$?"restricted":s(f)==="selection"?"basic":"calculated",definition:x,exception:N&&[N,ee].filter(Boolean).join(" by ")}});return{infoProvider:u(e.info_provider),characteristics:c,filters:h,variables:v,keyFigures:g,conditions:eo(t,l),exceptions:ro(e,t,l)}}function no(r){return{periods:A(r.periods),calculationType:u(r.calculation_type),stockKeyfigure:u(r.stock_keyfigure),demandKeyfigure:u(r.demand_keyfigure),timeGranularity:u(r.time_granularity)}}function io(r){let n=k(r.infoobject);if(!n)return null;let e=k(n.stock_coverage),t=u(n.iobj_type),i=u(n.inventory_type);return{iobjType:t,aggregation:u(n.aggregation),exceptionAggregation:u(n.exception_aggregation),exceptionRefIobj:u(n.exception_ref_iobj),unitIobj:u(n.unit_iobj),fixedUnit:u(n.fixed_unit),fixedCurrency:u(n.fixed_currency),decimals:A(n.decimals),inventoryType:i,inflowIobj:u(n.inflow_iobj),outflowIobj:u(n.outflow_iobj),valueChangeIobj:u(n.value_change_iobj),stockCoverage:e&&no(e),hasMasterData:R(n.has_master_data),hasTexts:R(n.has_texts),textsLanguageDependent:R(n.texts_language_dependent),textsTimeDependent:R(n.texts_time_dependent),hasHierarchies:R(n.has_hierarchies),hierarchyTimeDependency:u(k(n.hierarchy_props)?.time_dependency),compounding:L(w(r.iobj_compounding).map(s=>s.compound_iobj)),attributes:w(r.iobj_attributes).map(s=>({name:u(s.attribute_iobj)??"",type:u(s.attr_type),timeDependent:R(s.time_dependent),navName:u(s.nav_name)})),isKeyFigure:t==="KYF",isNonCumulative:i==="1"||i==="2"}}var Gn={activate_data:["Activate data","activateData"],write_changelog:["Write change log","writeChangelog"],unique_records:["Unique data records","uniqueDataRecords"],direct_update:["Direct update","directUpdate"],planning_mode:["Planning mode","planningMode"],is_ncum:["Non-cumulative key figures","isNcum"],snapshot:["Snapshot scenario","snapShotScenario"],cube_delta_only:["Cube delta only","cubeDeltaOnly"]};function so(r){let n=k(r.adso_settings);if(!n)return null;let e=new Set(["ncumtim",...Object.values(Gn).map(([,s])=>s)]),t=[];for(let[s,[o]]of Object.entries(Gn)){let l=R(n[s]);l!==null&&t.push({label:o,value:l?"Yes":"No"})}let i=u(n.ncum_time);i!==null&&t.push({label:"Non-cumulative time characteristic",value:i});for(let[s,o]of Object.entries(k(n.settings)??{})){let l=u(o);!e.has(s)&&l!==null&&t.push({label:X(s),value:Dt(l)})}return{modelType:u(n.model_type),rows:t}}function oo(r){let n={};for(let[e,t]of Object.entries(r)){let i=u(t);i!==null&&(n[e]=i)}return n.join_type===n.joinType&&delete n.join_type,{leftFields:L(r.left_fields),rightFields:L(r.right_fields),properties:n}}function ao(r){return["hcpr_settings","hcpr_nodes","hcpr_inputs","hcpr_mappings"].some(e=>e in r)?{nodes:w(r.hcpr_nodes).map(e=>({name:u(e.node)??"",type:u(e.node_type),isDefault:R(e.is_default)??!1,joins:w(e.joins).map(oo)})),inputs:w(r.hcpr_inputs).map(e=>({node:u(e.node)??"",input:u(e.input)??"",alias:u(e.alias),provider:u(e.provider),providerType:u(e.provider_type)})),mappings:w(r.hcpr_mappings).map(e=>({node:u(e.node)??"",input:u(e.input)??"",target:u(e.target_field)??"",source:u(e.source_field),constant:typeof e.constant=="string"?e.constant:null,isNull:R(e.is_null)??!1}))}:null}function lo(r){if(!["trfn_settings","trfn_rules","trfn_routines"].some(t=>t in r))return null;let e=k(r.trfn_settings);return{sourceName:u(e?.source_name),sourceType:u(e?.source_type),targetName:u(e?.target_name),targetType:u(e?.target_type),rules:w(r.trfn_rules).map(t=>({ruleId:u(t.rule_id),groupId:u(t.group_id),ruleType:u(t.rule_type),kind:u(t.kind),sourceFields:L(t.source_fields),targetFields:L(t.target_fields),formula:u(t.formula),constant:u(t.constant),lookupObject:u(t.lookup_object),lookupType:u(t.lookup_type),routineClass:u(t.routine_class),routineMethod:u(t.routine_method)})),routines:w(r.trfn_routines).map(t=>({kind:u(t.kind),className:u(t.class_name),method:u(t.method),field:u(t.field),language:u(t.language),source:u(t.abap_source)}))}}function co(r){let n=k(Array.isArray(r)?r[0]:r);return n?u(n.reason)??"the system does not serve it":null}function Yn(r){if(!D(r))return null;let n=L(r.unknown_parts);return{raw:r,infoObject:io(r),adso:so(r),hcpr:ao(r),trfn:lo(r),query:Wn(r),dtp:zn(r),rsds:qn(r),chain:Un(r),providerFields:w(r.provider_fields).map(e=>({name:u(e.name)??"",infoObject:u(e.info_object),dimension:u(e.dimension),role:u(e.role),aggregation:u(e.aggregation)})),detailsUnavailable:co(r.details_unavailable),schemaComplete:R(r.schema_complete)??!0,unknownParts:n,unknownPartsTotal:A(r.unknown_parts_total)??n.length}}function po(r){let n=k(r?.exception_aggregation),e=u(n?.type);if(!n||e===null)return null;let t=L(n.ref_characteristics),i=t.length?t.join(", "):u(n.ref_characteristic);return i===null?e:`${e} by ${i}`}function uo(r){let n=k(r.annotations);return{name:m(r.name)??"",dataType:m(r.data_type),role:m(r.role),description:m(r.description),length:A(r.length),decimals:A(r.decimals),aggregation:m(r.aggregation),unit:m(r.unit),formula:m(r.formula),isKey:R(r.is_key)??!1,checkTable:m(r.check_table),fixedValues:Array.isArray(r.fixed_values)?r.fixed_values:null,sourceExpression:m(r.source_expression),annotations:Array.isArray(r.annotations)?r.annotations:null,notes:n,exceptionAggregation:po(n),nonCumulative:n?.non_cumulative===!0}}function jt(r){let n=m(r.biz_curated_by),e=m(r.biz_curated_at);return{id:m(r.id)??"",domain:m(r.domain)??"",objectType:m(r.object_type)??"",objectSubtype:m(r.object_subtype),technicalName:m(r.technical_name)??"",displayName:m(r.display_name)??"",packageOrInfoarea:m(r.package_or_infoarea),bizDefinition:m(r.biz_definition),bizOwner:m(r.biz_owner),bizLob:m(r.biz_lob),bizConfidentiality:m(r.biz_confidentiality),bizCuratedBy:n,bizCuratedAt:e,extractedAt:m(r.extracted_at),changedAt:m(r.changed_at),sourceTable:m(r.source_table),fields:w(r.fields).map(uo),bw:Yn(r.bw),isCurated:n!==null||e!==null}}function mo(r){let n=jt(r);return{...n,isCurated:n.isCurated||r.curated===!0}}function Qn(r){return{hits:w(r.hits).map(n=>({entity:mo(n),score:typeof n.score=="number"?n.score:0,similar:typeof n.curated=="boolean"&&typeof n.score=="number"&&n.score<=100})),hasMore:R(r.has_more)??!1,nextCursor:A(r.next_cursor)}}function Xn(r){return{id:m(r.id)??"",fromId:m(r.from_id)??"",toId:m(r.to_id)??"",kind:m(r.kind)??"",kinds:L(r.kinds).length?L(r.kinds):[m(r.kind)??""],fromSubtype:m(r.from_subtype)??m(r.from_object_subtype),toSubtype:m(r.to_subtype)??m(r.to_object_subtype),resolution:m(r.resolution)??"",detail:k(r.detail),depth:A(r.depth),fromTechnicalName:m(r.from_technical_name),fromObjectType:m(r.from_object_type),fromDisplayName:m(r.from_display_name),toTechnicalName:m(r.to_technical_name),toObjectType:m(r.to_object_type),toDisplayName:m(r.to_display_name)}}function xr(r){return{edges:w(r.edges).map(Xn),hasMore:R(r.has_more)??!1,nextCursor:A(r.next_cursor)}}function $r(r){return{chain:w(r.chain).map(Xn),truncated:R(r.truncated)??!1,truncatedBy:m(r.truncated_by)}}function Zn(r){return w(r.fields).map(n=>({name:m(n.name)??"",formula:m(n.formula)??""}))}function ho(r){return{id:m(r.id)??"",startedAt:m(r.started_at)??"",finishedAt:m(r.finished_at)??"",mode:m(r.mode)??"",scope:m(r.scope)??"",added:A(r.added)??0,changed:A(r.changed)??0,removed:A(r.removed)??0,unchanged:A(r.unchanged)??0,status:m(r.status)??"",warnings:(Array.isArray(r.warnings)?r.warnings:[]).flatMap(go),warningCount:A(r.warning_count)??(Array.isArray(r.warnings)?r.warnings.length:0),incompleteScopes:L(r.incomplete_scopes)}}function go(r){if(typeof r=="string")return[{message:r,count:1}];let n=k(r),e=m(n?.message);return e===null?[]:[{message:e,count:A(n?.count)??1}]}function ei(r){return w(r.runs).map(ho)}function ti(r){let n=k(r.cache_last_run);return{entityCount:A(r.entity_count)??0,fieldCount:A(r.field_count)??0,edgeCount:A(r.edge_count)??0,unresolvedEdgeCount:A(r.unresolved_edge_count)??0,curatedEntityCount:A(r.curated_entity_count)??0,schemaVersion:A(r.schema_version)??0,systemSid:m(r.system_sid),systemSids:Array.isArray(r.system_sids)?r.system_sids.map(String):[],cacheSyncedAt:m(r.cache_synced_at),cacheSyncedScope:m(r.cache_synced_scope),cacheLastRun:n&&{finishedAt:m(n.finished_at)??"",scope:m(n.scope)??"",status:m(n.status)??""}}}function ri(r){return{domain:m(r.domain)??"",objectType:m(r.object_type)??"",count:A(r.count)??0}}function ni(r){return w(r.types).map(ri)}function ii(r){return w(r.subtypes).map(n=>({...ri(n),objectSubtype:m(n.object_subtype)??""}))}function si(r){return{svg:m(r.svg),renderer:m(r.renderer)??"none",reason:m(r.reason),nodes:w(r.nodes).map(n=>({id:m(n.id)??"",technicalName:m(n.technical_name)??"",objectType:m(n.object_type)??"",subtype:m(n.subtype)??"",displayName:m(n.display_name)??"",depth:A(n.depth)??0})),edges:w(r.edges).map(n=>({fromId:m(n.from_id)??"",toId:m(n.to_id)??"",kind:m(n.kind)??""})),truncated:R(r.truncated)??!1,omitted:{upstream:A(k(r.omitted)?.upstream)??0,downstream:A(k(r.omitted)?.downstream)??0}}}var Bt=r=>{let n=k(r)??{};return{id:m(n.id)??"",technicalName:m(n.technical_name)??"",objectType:m(n.object_type)??"",displayName:m(n.display_name)??""}},oi=r=>{let n=k(r);return n?{kind:m(n.kind)??"",className:m(n.class)??"",method:m(n.method)??"",code:m(n.code)}:null},fo=r=>D(r)?u(r.kind)??u(r.type):u(r);function vo(r){let n=u(r.op)??"",e=u(r.low)??"",t=u(r.high)??"",i=t?`${e} – ${t}`:e,s=u(r.routine),o=[r.excluding===!0?"not":"",n&&n!=="EQ"&&n!=="BT"?n:"",i].filter(Boolean).join(" ");return s?`${o?`${o}; `:""}routine ${s}`:o||"any value"}function ai(r){let n=k(r.dtp);return{from:Bt(r.from),to:Bt(r.to),kinds:L(r.kinds),label:m(r.label)??"",fields:w(r.fields).map(e=>{let t=k(e.lookup);return{toField:m(e.to_field)??"",fromFields:L(e.from_fields),kind:m(e.kind)??"",changes:R(e.changes)??!1,ruleType:m(e.rule_type),rule:u(e.rule),formula:u(e.formula),constant:typeof e.constant=="string"?e.constant:null,lookup:t?{object:m(t.object)??"",type:m(t.type)??""}:null,routine:oi(e.routine),steps:(Array.isArray(e.steps)?e.steps:[]).map(fo).filter(i=>!!i),role:m(e.role),edgeKind:m(e.edge_kind)}}),transformation:k(r.transformation)?Bt(r.transformation):null,routines:(Array.isArray(r.routines)?r.routines:[]).map(oi).filter(e=>!!e),dtp:n?{id:m(n.id)??"",technicalName:m(n.technical_name)??"",displayName:m(n.display_name)??"",type:m(n.type)??"",source:m(k(n.source)?.name)??"",sourceType:m(k(n.source)?.type)??"",target:m(k(n.target)?.name)??"",targetType:m(k(n.target)?.type)??"",sourceSystem:m(n.source_system)??"",extractionMode:m(n.extraction_mode)??"",settings:k(n.settings)??{},filters:w(n.filters).map(e=>({field:u(e.field)??u(e.name)??"",text:vo(e)})),filterNote:m(n.filter_note)}:null,transformations:w(r.transformations).map(e=>({...Bt(e),fromId:m(e.from_id)??"",toId:m(e.to_id)??""})),note:m(r.note)}}function li(r){return{id:m(r.id)??"",field:m(r.field)??"",svg:m(r.svg),renderer:m(r.renderer)??"none",reason:m(r.reason),nodes:w(r.nodes).map(n=>({id:m(n.id)??"",entityId:m(n.entity_id)??"",field:m(n.field)??"",technicalName:m(n.technical_name)??"",objectType:m(n.object_type)??"",subtype:m(n.subtype)??"",displayName:m(n.display_name)??"",objectLabel:m(n.object_label)??m(n.technical_name)??"",lane:m(n.lane)??"",depth:A(n.depth)??0})),edges:w(r.edges).map(n=>({fromId:m(n.from_id)??"",toId:m(n.to_id)??"",kind:m(n.kind)??"",label:m(n.label)??"",rule:m(n.rule)??"",changes:R(n.changes)??!1,ruleType:m(n.rule_type),formula:u(n.formula),constant:typeof n.constant=="string"?n.constant:null})),constants:w(r.constants).map(n=>({toId:m(n.to_id)??"",constant:m(n.constant)??""})),hops:w(r.hops).map(n=>({id:m(n.id)??"",field:m(n.field)??"",technicalName:m(n.technical_name)??"",objectType:m(n.object_type)??""})),complete:R(r.complete)??!0,truncated:R(r.truncated)??!1,note:m(r.note)}}var bo={direct:"Direct",copied:"Copied",renamed:"Renamed",formula:"Formula",constant:"Constant",routine:"Routine",read:"Lookup",time:"Time conversion",conversion:"Conversion",initial:"Initial value",noupdate:"No update",hierarchy:"Hierarchy"},Ft={direct:"=",copied:"=",renamed:"N",formula:"ƒ",constant:"1"},zt=r=>bo[r]??(r?r.charAt(0).toUpperCase()+r.slice(1):"—");var yo="erpl-edge-close",wo="erpl-edge-open",kr=(r,n)=>ie(r,n).title,xo=(r,n)=>({name:"relate",id:r,lens:"fields",field:n}),se=class extends _{constructor(){super(...arguments);this.fromId="";this.toId="";this.failure="";this.request=0;this.wantsFocus=!1}willUpdate(e){["fromId","toId","transport"].some(t=>e.has(t))&&this.load()}async load(){let e=++this.request;if(this.detail=void 0,this.failure="",!(!this.transport||!this.fromId||!this.toId))try{let t=await this.transport.lineageEdge(this.fromId,this.toId);e===this.request&&(this.detail=t)}catch(t){e===this.request&&(this.failure=H(t))}}focus(){this.wantsFocus=!0,this.renderRoot.querySelector("h3")?.focus()}updated(){this.wantsFocus&&(this.renderRoot.querySelector("h3")?.focus(),(this.detail||this.failure)&&(this.wantsFocus=!1))}close(){this.dispatchEvent(new CustomEvent(yo,{bubbles:!0,composed:!0}))}trace(e){B(this,xo(this.toId,e))}link(e,t){return a`<a href=${P(e)} @click=${i=>I(this,i,e)}>${t}</a>`}renderRoutine(e,t){let i=[e.className,e.method].filter(Boolean).join("=>");return e.code?a`<details><summary>${t}${i?a`: <span class="mono">${i}</span>`:d}</summary>
      <pre>${e.code}</pre></details>`:a`<div class="meta">${t}${i?a`: <span class="mono">${i}</span>`:d} · code not in the catalog</div>`}renderRule(e){let t=Ft[e.kind];return a`<div class=${e.changes?"changes":""}>
        ${t?a`<span class="sign" aria-hidden="true">${t}</span>`:d}${zt(e.kind)}
        ${e.changes?a`<span class="meta"> · changes the value</span>`:d}
      </div>
      ${e.formula?a`<div class="rule-detail mono">${e.formula}</div>`:d}
      ${e.constant!==null?a`<div class="rule-detail">Constant <span class="mono">${e.constant||"(empty)"}</span></div>`:d}
      ${e.lookup?a`<div class="rule-detail">Reads <span class="mono">${e.lookup.object}</span>${e.lookup.type?` (${e.lookup.type})`:""}</div>`:d}
      ${e.steps.length?a`<div class="rule-detail meta">then ${e.steps.join(", ")}</div>`:d}
      ${e.routine?a`<div class="rule-detail">${this.renderRoutine(e.routine,"Routine")}</div>`:d}
      ${e.role?a`<div class="rule-detail meta">${X(e.role)}</div>`:d}`}renderFields(e){if(!e.fields.length)return d;let t=(i,s)=>{i.key==="Enter"&&i.target===i.currentTarget&&this.trace(s)};return a`<section aria-label="Fields">
      <table>
        <colgroup><col style="width:30%" /><col style="width:28%" /><col /></colgroup>
        <thead><tr><th scope="col">Target field</th><th scope="col">← Source field</th><th scope="col">Rule</th></tr></thead>
        <tbody>
          ${e.fields.map(i=>a`<tr class="field" @click=${s=>{s.target.closest("details, a")||this.trace(i.toField)}} @keydown=${s=>t(s,i.toField)}>
              <td><button class="trace" title="Trace ${i.toField}"
                aria-label="Trace ${i.toField} in ${e.to.technicalName}"
                @click=${s=>{s.stopPropagation(),this.trace(i.toField)}}>${i.toField}</button></td>
              <td class="mono">${i.fromFields.length?i.fromFields.join(", "):a`<span class="meta">none</span>`}</td>
              <td>${this.renderRule(i)}</td>
            </tr>`)}
        </tbody>
      </table>
      <p class="meta">Select a field to trace it hop by hop.</p>
    </section>`}renderDtp(e){let t=e.dtp;if(!t)return d;let i=[["DTP",this.link({name:"entity",id:t.id},kr(t.technicalName,t.displayName))],["Type",t.type],["Source",[t.source,t.sourceType&&`(${t.sourceType})`].filter(Boolean).join(" ")],["Target",[t.target,t.targetType&&`(${t.targetType})`].filter(Boolean).join(" ")],["Source system",t.sourceSystem],["Extraction mode",t.extractionMode&&X(t.extractionMode)],["Filter",t.filters.length?a`${t.filters.map(o=>a`<div><span class="mono">${o.field}</span> ${o.text}</div>`)}`:a`<span class="note">${t.filterNote??"none"}</span>`]],s=Object.entries(t.settings);return a`<section aria-label="Data transfer process">
      <div class="label caps">Data transfer process</div>
      <dl>${i.filter(([,o])=>o).map(([o,l])=>a`<dt>${o}</dt><dd>${l}</dd>`)}</dl>
      ${s.length?a`<details><summary>All settings</summary><dl>
            ${s.map(([o,l])=>a`<dt>${X(o)}</dt><dd class="mono">${typeof l=="object"?JSON.stringify(l):String(l)}</dd>`)}
          </dl></details>`:d}
      ${e.transformations.length?a`<p>The fields are mapped by ${e.transformations.map((o,l)=>a`${l?", ":""}<button class="link" @click=${()=>this.dispatchEvent(new CustomEvent(wo,{detail:{fromId:o.id,toId:o.toId},bubbles:!0,composed:!0}))}>
              ${kr(o.technicalName,o.displayName)}</button>`)}.</p>`:d}
    </section>`}render(){if(this.failure)return a`<header><h3 tabindex="-1">Arrow</h3>${this.renderClose()}</header>
        <p class="error" role="alert">Could not load this arrow: ${this.failure}</p>`;let e=this.detail;if(!e)return a`<header><h3 tabindex="-1">Arrow</h3>${this.renderClose()}</header><p class="meta">Loading…</p>`;let t=i=>a`${this.link({name:"entity",id:i.id},kr(i.technicalName,i.displayName))} <span class="type">${i.objectType}</span>`;return a`<header><h3 tabindex="-1">${e.label||"Link"}</h3>${this.renderClose()}</header>
      <p class="ends">${t(e.from)} → ${t(e.to)}</p>
      ${e.routines.length?a`<section aria-label="Routines">${e.routines.map(i=>this.renderRoutine(i,`${X(i.kind)} routine`))}</section>`:d}
      ${this.renderFields(e)}
      ${e.note?a`<p class="note">${e.note}</p>`:d}
      ${this.renderDtp(e)}`}renderClose(){return a`<button class="close" aria-label="Close the arrow's details" title="Close (Escape)" @click=${()=>this.close()}>×</button>`}};se.styles=[S,G,T`
      :host { display: block; min-width: 0; }
      header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      h3 { flex: 1; margin: 0; font-size: var(--text-page-title-size); font-weight: 600; overflow-wrap: anywhere; }
      .close { flex: none; width: 28px; height: 28px; border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); color: var(--ink); font: inherit; cursor: pointer; }
      .close:hover { background: var(--inset-bg); }
      .ends { margin: var(--space-xxs) 0 var(--space-sm); color: var(--ink-muted); overflow-wrap: anywhere; }
      .ends .type { color: var(--ink-subtle); font-size: var(--text-meta-size); }
      section { margin-top: var(--space-sm); }
      .label { margin-bottom: var(--space-xxs); }
      table { width: 100%; border-collapse: collapse; table-layout: fixed; }
      th { text-align: left; font-weight: 600; color: var(--ink-muted); font-size: var(--text-meta-size);
        padding: 4px 6px 4px 0; border-bottom: 1px solid var(--line); }
      td { padding: 5px 6px 5px 0; vertical-align: top; border-bottom: 1px solid var(--line); overflow-wrap: anywhere; }
      tr.field { cursor: pointer; }
      tr.field:hover, tr.field:focus-within { background: var(--inset-bg); }
      tr.field button.trace { all: unset; cursor: pointer; color: var(--primary); font-family: var(--font-mono);
        font-size: var(--text-mono-size); overflow-wrap: anywhere; }
      tr.field button.trace:focus-visible { outline: 2px solid var(--primary); outline-offset: 2px; border-radius: 2px; }
      .sign { display: inline-block; min-width: 1.4em; padding: 0 3px; margin-right: 4px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-xs); text-align: center; font-family: var(--font-mono); font-size: var(--text-meta-size); }
      .changes .sign { border-color: var(--primary); color: var(--primary); font-weight: 700; }
      .rule-detail { margin-top: 2px; }
      pre { margin: var(--space-xxs) 0 0; padding: var(--space-xs); max-height: 320px; overflow: auto;
        background: var(--inset-bg); border-radius: var(--radius-xs); font-family: var(--font-mono);
        font-size: var(--text-mono-size); white-space: pre; }
      details > summary { cursor: pointer; color: var(--primary); }
      .note { color: var(--ink-muted); }
      .error { color: var(--danger); }
      dl { display: grid; grid-template-columns: minmax(0, 40%) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
      dt { color: var(--ink-muted); }
      .link { all: unset; cursor: pointer; color: var(--primary); }
      .link:hover { text-decoration: underline; }
      .link:focus-visible { outline: 2px solid var(--primary); outline-offset: 2px; }
    `],p([y({attribute:"from-id"})],se.prototype,"fromId",2),p([y({attribute:"to-id"})],se.prototype,"toId",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],se.prototype,"transport",2),p([b()],se.prototype,"detail",2),p([b()],se.prototype,"failure",2),se=p([C("erpl-edge-panel")],se);var $o="erpl-graph-state",di="(prefers-color-scheme: dark)",ko=.6,_o=1.25,qt=1.25,To=240,Co=16;function So({upstream:r,downstream:n}){return!r&&!n?"Not everything is shown: the lineage goes on beyond this graph.":`Not everything is shown: ${[r&&`${r} upstream`,n&&`${n} downstream`].filter(Boolean).join(" and ")} objects are left out.`}function _r(){let r=document.documentElement.dataset.theme;return r==="light"||r==="dark"?r:window.matchMedia?.(di).matches?"dark":"light"}var z=class extends _{constructor(){super();this.entityId="";this.direction="both";this.depth=3;this.thumbnail=!1;this.resizable=!1;this.unavailable="";this.zoom=null;this.natural=0;this.naturalHeight=0;this.centred="";this.tall=0;this.height=new pe({name:"height.lineage",min:200,max:()=>window.innerHeight*3});this.request=0;this.onScheme=()=>void this.load();new xe(this,[this.height])}connectedCallback(){super.connectedCallback(),this.scheme=window.matchMedia?.(di),this.scheme?.addEventListener("change",this.onScheme)}disconnectedCallback(){this.scheme?.removeEventListener("change",this.onScheme),this.resize?.disconnect(),this.resize=void 0,super.disconnectedCallback()}willUpdate(e){["entityId","direction","depth","transport"].some(t=>e.has(t))&&(this.picture=void 0,this.unavailable="",this.zoom=null,this.arrow=void 0,this.load())}updated(){let e=this.resizable?this.height.size:void 0;this.toggleAttribute("data-sized",e!==void 0),e!==void 0&&this.style.setProperty("--graph-height",`${e}px`),this.size(),this.resizable&&(this.tall=this.renderRoot.querySelector(".canvas")?.offsetHeight??0);let t=this.unavailable?"none":this.picture?this.picture.diagram.edges.length?"ready":"empty":"loading";this.dataset.state!==t&&(this.dataset.state=t,this.dispatchEvent(new CustomEvent($o,{detail:t})))}size(){let e=this.renderRoot.querySelector(".canvas"),t=this.picture?.svg;if(!e||!t||this.thumbnail||!this.natural)return;if(!this.resize&&typeof ResizeObserver<"u"){this.resize=new ResizeObserver(()=>this.zoom===null&&this.size()),this.resize.observe(this);let l=this.getRootNode().host;l&&this.resize.observe(l)}this.resize&&this.observed!==e&&(this.observed&&this.resize.unobserve(this.observed),this.resize.observe(e),this.observed=e),this.fitFrame(e);let i=e.clientWidth,s=this.scale(e);t.style.width=`${Math.round(this.natural*s)}px`;let o=this.zoom===null?`${i}x${this.highest(e)}`:this.centred;i&&(this.shown!==this.picture||this.centred!==o)&&(this.shown=this.picture,this.centred=o,this.centre(e))}fitFrame(e){let t=getComputedStyle(this),i=Number.parseFloat(t.getPropertyValue("--erpl-frame-height"));if(!i){e.style.maxHeight="";return}let s=Number.parseFloat(t.getPropertyValue("--erpl-graph-max-height"))||1/0,o=i-e.getBoundingClientRect().top-Co;e.style.maxHeight=`${Math.round(Math.max(To,Math.min(s,o)))}px`}highest(e){return(this.resizable?this.height.size:void 0)??(Number.parseFloat(getComputedStyle(e).maxHeight)||0)}scale(e){if(this.zoom!==null)return this.zoom;let t=e?.clientWidth??0;if(!t)return 1;let i=this.highest(e),s=this.resizable?window.innerHeight-e.getBoundingClientRect().top:0;s>this.height.min&&(i=Math.min(i||s,s));let o=i&&this.naturalHeight?i/this.naturalHeight:1/0;return Math.min(_o,Math.max(ko,Math.min(t/this.natural,o)))}centre(e){let t=e.querySelector("polyline.dp-edge.selected")??e.querySelector("rect.current");if(!t)return;let i=t.getBoundingClientRect(),s=e.getBoundingClientRect();i.left>=s.left&&i.right<=s.right&&i.top>=s.top&&i.bottom<=s.bottom||(e.scrollLeft+=i.left+i.width/2-(s.left+s.width/2),e.scrollTop+=i.top+i.height/2-(s.top+s.height/2))}zoomBy(e){let t=this.renderRoot.querySelector(".canvas"),i=this.scale(t)*e;this.zoom=Math.min(4,Math.max(.2,Math.round(i*100)/100))}fit(){this.zoom=null,this.centred=""}async load(){let e=++this.request,{transport:t,entityId:i,direction:s,depth:o}=this;if(!(!t||!i))try{let l=await t.lineageDiagram(i,{direction:s,maxDepth:o,variant:_r()});if(e!==this.request)return;let c=l.renderer!=="none"&&l.svg?Lt(l.svg):null;if(!c){this.picture=void 0,this.unavailable=l.reason??"the server sent no picture";return}this.unavailable="",this.picture={diagram:l,svg:this.prepare(c,l)}}catch(l){if(e!==this.request)return;this.picture=void 0,this.unavailable=l instanceof Error?l.message:String(l)}}prepare(e,t){this.natural=Number.parseFloat(e.getAttribute("width")??"")||0,this.naturalHeight=Number.parseFloat(e.getAttribute("height")??"")||0,e.removeAttribute("height"),e.setAttribute("width","100%"),e.setAttribute("role","group"),e.setAttribute("aria-label",e.getAttribute("data-summary")??"Lineage diagram");let i=new Map(t.nodes.map(s=>[s.id,s]));for(let s of e.querySelectorAll("rect[data-node]")){let o=i.get(s.getAttribute("data-node"));if(!o||(o.id===this.entityId&&(s.classList.add("current"),s.setAttribute("aria-current","true")),this.thumbnail))continue;s.setAttribute("tabindex","0"),s.setAttribute("role","link");let l=o.displayName===o.technicalName?"":o.displayName;s.setAttribute("aria-label",[o.technicalName,o.subtype||o.objectType,l].filter(Boolean).join(", "))}return this.thumbnail||this.prepareArrows(e,t),e}prepareArrows(e,t){let i=new Map(t.nodes.map(l=>[l.id,vr(l.technicalName)&&l.displayName?l.displayName:l.technicalName])),s=new Set(t.edges.map(l=>`${l.fromId}>${l.toId}`)),o=new Map;for(let l of e.querySelectorAll("text.dp-edge-label"))o.set(`${l.getAttribute("data-from")}>${l.getAttribute("data-to")}`,l.textContent??"");for(let l of e.querySelectorAll("[data-from][data-to]")){let c=`${l.getAttribute("data-from")}>${l.getAttribute("data-to")}`;if(!s.has(c)||(l.setAttribute("data-arrow",c),l.localName==="text"&&l.removeAttribute("pointer-events"),l.localName!=="polyline"||!l.classList.contains("dp-edge")))continue;let h=l.cloneNode(!1);h.removeAttribute("class"),h.classList.add("edge-hit"),h.removeAttribute("tabindex"),h.setAttribute("stroke-width","14"),h.setAttribute("aria-hidden","true"),l.before(h);let[v,g]=[l.getAttribute("data-from"),l.getAttribute("data-to")],f=o.get(c)||"link";l.setAttribute("tabindex","0"),l.setAttribute("role","button"),l.setAttribute("aria-label",`${f}: ${i.get(v)??v} to ${i.get(g)??g}. Show its fields`)}this.markArrow(e)}markArrow(e=this.picture?.svg){if(!e)return;let t=this.arrow?`${this.arrow.fromId}>${this.arrow.toId}`:"";for(let i of e.querySelectorAll("[data-arrow]"))i.classList.toggle("selected",i.getAttribute("data-arrow")===t)}async showArrow(e,t){if(this.arrow=e,this.markArrow(),!e||!t)return;await this.updateComplete;let i=this.renderRoot.querySelector("erpl-edge-panel");await i?.updateComplete,i?.focus()}closeArrow(){let e=this.arrow&&`${this.arrow.fromId}>${this.arrow.toId}`;if(this.showArrow(void 0,!1),!e)return;[...this.picture?.svg.querySelectorAll("polyline.dp-edge[data-arrow]")??[]].find(i=>i.getAttribute("data-arrow")===e)?.focus()}open(e){let t=e.target.closest("[data-arrow]");if(t&&!this.thumbnail){let[o,l]=[t.getAttribute("data-from"),t.getAttribute("data-to")];e.preventDefault(),this.showArrow({fromId:o,toId:l},e instanceof KeyboardEvent);return}let s=e.target.closest("rect[data-node]")?.getAttribute("data-node");this.thumbnail||!s||!this.picture?.diagram.nodes.some(o=>o.id===s)||(e.preventDefault(),B(this,{name:"entity",id:s}))}onKey(e){e.key==="Enter"||e.key===" "?this.open(e):e.key==="+"||e.key==="="?this.zoomBy(qt):e.key==="-"?this.zoomBy(1/qt):e.key==="0"?this.fit():e.key==="Escape"&&this.arrow&&this.closeArrow()}render(){if(this.unavailable)return this.thumbnail?d:a`<p class="meta note">No graph: ${this.unavailable}</p><slot name="fallback"></slot>`;let e=this.picture;if(!e)return this.transport&&this.entityId?a`<p class="meta">Loading…</p>`:d;let{diagram:t,svg:i}=e;if(this.thumbnail){let s={name:"relate",id:this.entityId,lens:"lineage",view:"graph"};return a`<a href=${P(s)} aria-label="Open the lineage graph"
        @click=${o=>I(this,o,s)}><div class="canvas">${i}</div>
        ${t.truncated?a`<span class="meta">Cut off: open the full graph</span>`:d}</a>`}return a`<div class="tools" role="group" aria-label="Zoom">
        <button type="button" aria-label="Zoom out" title="Zoom out (-)" @click=${()=>this.zoomBy(1/qt)}>−</button>
        <button type="button" aria-label="Zoom in" title="Zoom in (+)" @click=${()=>this.zoomBy(qt)}>+</button>
        <button type="button" aria-label="Fit to view" title="Fit to view (0)" @click=${()=>this.fit()}>Fit</button>
      </div>
      <div class="body ${this.arrow?"with-panel":""}">
        <div class="canvas" tabindex="0" aria-label="Lineage graph; plus, minus and 0 zoom; select an arrow for its fields"
          @click=${this.open} @keydown=${this.onKey}>${i}</div>
        ${this.arrow?a`<erpl-edge-panel role="region" aria-label="Fields of the arrow" from-id=${this.arrow.fromId}
              to-id=${this.arrow.toId} .transport=${this.transport}
              @keydown=${s=>s.key==="Escape"&&this.closeArrow()}
              @erpl-edge-close=${()=>this.closeArrow()}
              @erpl-edge-open=${s=>void this.showArrow(s.detail,!0)}></erpl-edge-panel>`:d}
      </div>
      ${this.resizable?a`<erpl-splitter pane="above" label="Resize lineage graph height" .panel=${this.height}
            .now=${this.tall} .limit=${this.height.max}></erpl-splitter>`:d}
      ${t.edges.length?d:a`<p class="meta note">No data flow is recorded for this entity.</p>`}
      ${t.truncated?a`<p class="meta note">${So(t.omitted)}</p>`:d}`}};z.styles=[S,T`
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
      /* An arrow is clicked anywhere near its line, on its head or on its label. */
      polyline.edge-hit { stroke: transparent; fill: none; pointer-events: stroke; cursor: pointer; }
      polyline.dp-edge[data-arrow], polygon[data-arrow], text[data-arrow] { cursor: pointer; }
      polyline.edge-hit:hover + polyline.dp-edge, polyline.dp-edge[data-arrow]:hover,
      polyline.dp-edge.selected { stroke: var(--primary); stroke-width: 3.5px; }
      polyline.dp-edge[data-arrow]:focus { outline: none; }
      polyline.dp-edge[data-arrow]:focus-visible { stroke: var(--primary); stroke-width: 5px; }
      text[data-arrow]:hover, text[data-arrow].selected { fill: var(--primary); text-decoration: underline; }
      polygon[data-arrow].selected { fill: var(--primary); stroke: var(--primary); }
      .body.with-panel { display: grid; grid-template-columns: minmax(0, 1fr) minmax(300px, 36%);
        gap: var(--space-sm); align-items: start; }
      .body > erpl-edge-panel { max-height: var(--erpl-graph-max-height, 75vh); overflow: auto;
        padding: var(--space-sm); border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); }
      :host { display: block; container-type: inline-size; }
      @container (max-width: 760px) {
        .body.with-panel { grid-template-columns: minmax(0, 1fr); }
        .body > erpl-edge-panel { max-height: none; }
      }
      a { display: block; }
      .note { margin-top: var(--space-xs); }
    `],p([y({attribute:"entity-id"})],z.prototype,"entityId",2),p([y()],z.prototype,"direction",2),p([y({type:Number})],z.prototype,"depth",2),p([y({type:Boolean,reflect:!0})],z.prototype,"thumbnail",2),p([y({type:Boolean,reflect:!0})],z.prototype,"resizable",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],z.prototype,"transport",2),p([b()],z.prototype,"picture",2),p([b()],z.prototype,"unavailable",2),p([b()],z.prototype,"zoom",2),p([b()],z.prototype,"arrow",2),p([b()],z.prototype,"tall",2),z=p([C("erpl-lineage-graph")],z);var $e=(r,n)=>r<n?-1:r>n?1:0;function Ao(r,n){return n==="from"?{id:r.fromId,name:r.fromTechnicalName,title:r.fromDisplayName,objectType:r.fromObjectType??"",subtype:r.fromSubtype}:{id:r.toId,name:r.toTechnicalName,title:r.toDisplayName,objectType:r.toObjectType??"",subtype:r.toSubtype}}function je(r){let n=new Map;for(let{edge:e,side:t}of r){let i=Ao(e,t),s=e.resolution==="resolved"?"":e.resolution,o=s!==""||i.name===null,l=n.get(i.id);l?(l.kinds=[...new Set([...l.kinds,...e.kinds])],o||Object.assign(l,{unsure:o,resolution:s})):n.set(i.id,{...i,kinds:[...new Set(e.kinds)],unsure:o,resolution:s,edge:e,side:t})}return[...n.values()]}var Le=(r,n)=>Ye(r.objectType,r.subtype??n.get(r.id)),Ut=r=>[...new Set(r.kinds.map(Xr))].join(", "),Tr=r=>r.resolution?`${Ut(r)} · ${r.resolution}`:Ut(r),ke=r=>r.name===null?r.id:ie(r.name,r.title).title;function ut(r,n){return[...r].sort((e,t)=>$e(Le(e,n),Le(t,n))||$e(ke(e),ke(t)))}function Vt(r,n,e){let t=[ke(r),r.name,r.title,Le(r,n),Tr(r)].join(" ").toLowerCase();return e.toLowerCase().split(/\s+/).every(i=>t.includes(i))}async function Ht(r,n){let e=[...Me].filter(i=>n.some(s=>s.objectType===i&&!s.subtype&&s.name!==null)),t=await Promise.all(e.map(i=>Dn(r,i)));return new Map(t.flatMap(i=>[...i]))}var Xe=class extends _{constructor(){super(...arguments);this.code=""}updated(){this.title=Pn(this.code)}render(){return a`${this.code}`}};Xe.styles=[S,T`
      :host { display: inline-block; flex: none; padding: 0 5px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-xs); font-size: 10px; font-weight: 600; line-height: 1.6;
        letter-spacing: 0.02em; color: var(--ink-muted); white-space: nowrap; vertical-align: 1px; }
      :host([code='']) { display: none; }
    `],p([y()],Xe.prototype,"code",2),Xe=p([C("erpl-type-badge")],Xe);function ci(r){return[{label:"System",value:m(r.system_sid)},{label:r.domain==="BW"?"InfoArea":"Package",value:m(r.package_or_infoarea)},{label:"Changed by",value:m(r.changed_by)},{label:"Changed at",value:ce(m(r.changed_at))},{label:"Extracted",value:ce(m(r.extracted_at))}].filter(n=>!!n.value)}function pi(r,n){return ut(r,n).map(e=>ui(e,Ut(e),n))}function ui(r,n,e){let t=r.name===null?"Not in the catalog":ie(r.name,r.title).detail||void 0;return{id:r.name===null?null:r.id,name:ke(r),what:n,code:Le(r,e),title:t,unsure:r.name===null}}function mi(r,n){let e=new Map,t=new Map;for(let i of r){let s=i.depth??1;i.toId!==n&&(!t.has(i.toId)||s<e.get(i.toId))&&(t.set(i.toId,i),e.set(i.toId,s))}return{rows:je([...t.values()].map(i=>({edge:i,side:"to"}))),hops:e}}function hi({rows:r,hops:n},e){return ut(r,e).map(t=>{let i=n.get(t.id);return ui(t,`${i} ${i===1?"hop":"hops"}`,e)})}var gi=500,fi=3,Ro=2,vi=20,Eo=8,U=class extends _{constructor(){super(...arguments);this.entityId="";this.noLineage=!1;this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.pictured=!1;this.subtypes=new Map;this.filters={};this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1,this.pictured=!1,this.filters={},this.subtypes=new Map;let{transport:t,entityId:i}=this;if(!t||!i)return;let s=async(h,v)=>{try{let g=await v();e===this.request&&(this.loaded={...this.loaded,[h]:g})}catch(g){let f=H(g);e===this.request&&(this.failures={...this.failures,[h]:f})}};s("provenance",async()=>ci(await t.callTool("catalog_get",{id:i,sections:["all"]})));let o=Promise.all([Ge(h=>t.edgesFrom(i,{maxResults:gi,cursor:h})),Ge(h=>t.edgesTo(i,{maxResults:gi,cursor:h}))]),l=async h=>{let v=await Ht(t,h);e===this.request&&v.size&&(this.subtypes=new Map([...this.subtypes,...v]))},c=async h=>{let v=je(It(h,...await o));return l(v),v};s("depends-on",()=>c("depends-on")),s("used-by",()=>c("used-by")),s("downstream",async()=>{let h=await t.lineage(i,{maxDepth:fi});e===this.request&&(this.truncated=h.truncated);let v=mi(h.chain,i);return l(v.rows),v}),s("drivers",async()=>(await t.driverTree(i)).filter(h=>h.formula).map(h=>({id:null,name:h.name,what:h.formula,mono:!0})))}renderRow(e){let t=e.id===null?null:{name:"entity",id:e.id},i=t?a`<a class="name mono" href=${P(t)}
          @click=${s=>I(this,s,t)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"} ${e.unsure?"unsure":""}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line"><span class="who">${i} ${e.code?a`<erpl-type-badge code=${e.code}></erpl-type-badge>`:d}</span><span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:d}
    </li>`}renderList(e,t){if(!t.length)return a`<p class="muted">None</p>`;let i=this.expanded.has(e)||t.length<=vi;return a`<ul>${(i?t:t.slice(0,vi)).map(s=>this.renderRow(s))}</ul>
      ${i?d:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${t.length}</button>`}`}renderRelated(e,t,i,s){let o=this.filters[e]??"",l=o?i.filter(c=>Vt(c,this.subtypes,o)):i;return a`${i.length>Eo?a`<input type="search" aria-label="Filter ${t}" placeholder="Filter ${i.length} by name or type"
            .value=${o} @input=${c=>this.filters={...this.filters,[e]:c.target.value}} />`:d}
      ${i.length&&!l.length?a`<p class="muted">No match</p>`:this.renderList(e,s(l))}`}renderSection(e,t,i,s){let o=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${t}></erpl-section-label>
      ${o!==void 0?a`<p class="error" role="alert">Could not load: ${o}</p>`:i===void 0?a`<p class="muted">Loading…</p>`:s(i)}
    </section>`}renderEdges(e,t){return this.renderSection(e,t,this.loaded[e],i=>this.renderRelated(e,t,i,s=>pi(s,this.subtypes)))}renderDownstream(){let e=this.loaded["used-by"]?.length??0;return this.renderSection("downstream","Downstream",this.loaded.downstream,t=>a`${this.renderRelated("downstream","Downstream",t.rows,i=>hi({rows:i,hops:t.hops},this.subtypes))}
      ${this.truncated?a`<p class="meta">The data flow continues beyond ${fi} hops.</p>`:d}
      ${!t.rows.length&&e?a`<p class="meta pointer">No data flows on from here; see Used by (${e}) above.</p>`:d}`)}render(){if(!this.entityId||!this.transport)return d;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,t=>a`<erpl-kv-table .entries=${t}></erpl-kv-table>`)}
      ${this.noLineage?d:a`<section data-section="lineage" ?hidden=${!this.pictured}>
            ${this.pictured?a`<erpl-section-label text="Lineage"></erpl-section-label>`:d}
            <erpl-lineage-graph thumbnail entity-id=${this.entityId} direction="both" depth=${Ro}
              .transport=${this.transport}
              @erpl-graph-state=${t=>this.pictured=t.detail==="ready"}
            ></erpl-lineage-graph>
          </section>`}
      ${this.renderEdges("depends-on","Depends on")} ${this.renderEdges("used-by","Used by")}
      ${this.renderDownstream()}
      ${e?this.renderSection("drivers","Drivers",this.loaded.drivers,t=>this.renderList("drivers",t)):d}`}};U.styles=[S,T`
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
    `],p([y({attribute:"entity-id"})],U.prototype,"entityId",2),p([y({type:Boolean,attribute:"no-lineage"})],U.prototype,"noLineage",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],U.prototype,"transport",2),p([b()],U.prototype,"loaded",2),p([b()],U.prototype,"failures",2),p([b()],U.prototype,"expanded",2),p([b()],U.prototype,"truncated",2),p([b()],U.prototype,"pictured",2),p([b()],U.prototype,"subtypes",2),p([b()],U.prototype,"filters",2),U=p([C("erpl-entity-rail")],U);var bi={infoarea:["InfoArea","InfoAreas"],package:["Package","Packages"]};function _e(r){if(!r)return"";let n=new Map;for(let e of r.split(",")){let[t,i]=e.split(/:(.*)/s);if(!i||!bi[t])return r;n.set(t,[...n.get(t)??[],i])}return[...n].map(([e,t])=>`${bi[e][t.length>1?1:0]} ${t.join(", ")}`).join(" · ")}var Oo=100,No=50,Po=150,Do=30,yi=new WeakMap,M=class extends _{constructor(){super(...arguments);this.selectedId="";this.domain="";this.query="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.only=null;this.chips=[];this.scope="";this.error="";this.searches=0;this.revealed=""}willUpdate(e){if(e.has("transport")){let t=this.transport&&yi.get(this.transport);this.types=void 0,this.listings=t?.listings??new Map,this.toggled=t?.toggled??new Set,this.text=t?.text??"",this.only=t?.only??null,this.hits=null,this.chips=[],this.revealed="",this.watch(),this.loadTree(),t&&t.revision!==this.transport?.revision&&this.reread()}e.has("query")&&this.query&&(this.text=this.query.trim()),(e.has("transport")||e.has("domain")||e.has("query"))&&this.text&&this.runSearch()}updated(){if(this.transport){let{text:t,only:i,toggled:s,listings:o}=this;yi.set(this.transport,{text:t,only:i,toggled:s,listings:o,revision:this.transport.revision})}let{reveal:e}=this;e&&e.id===this.selectedId&&this.revealed!==e.id&&this.types&&!this.text&&(this.revealed=e.id,this.open(e))}async open({id:e,domain:t,objectType:i,objectSubtype:s}){let o=`${t}/${i}`,l=s?`${o}/${s}`:o,c={domain:t,objectType:i,...s&&{objectSubtype:s}},h=new Set(this.toggled).add(o).add(l);h.delete(t),this.toggled=h;for(let v=0;v<Do;v++){let g=this.listings.get(l);if(g?.entities.some(f=>f.id===e)||g?.nextCursor===null||(await this.loadRows(l,c),this.listings.get(l)===g))break}await this.updateComplete,this.renderRoot.querySelector('[aria-current="page"]')?.scrollIntoView?.({block:"nearest"})}watch(){this.unwatch?.(),this.unwatch=this.transport?.onInvalidate?.(()=>{this.loadTree(),this.reread(),this.text&&this.runSearch()})}async reread(){let e=[...this.listings];this.listings=new Map,await Promise.all(e.map(([t,i])=>this.loadRows(t,i.options)))}connectedCallback(){super.connectedCallback(),this.hasUpdated&&this.watch()}disconnectedCallback(){super.disconnectedCallback(),this.unwatch?.(),clearTimeout(this.timer),this.timer=void 0}async attempt(e,t=()=>!0){this.error="";try{await e()}catch(i){t()&&(this.error=i instanceof Error?i.message:String(i))}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[t,i]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=t,this.subtypes=i)})}loadRows(e,t){let i=this.transport;if(i)return this.attempt(async()=>{let s=this.listings.get(e),o=await i.search("",{...t,maxResults:Oo,cursor:s?.nextCursor??void 0});i!==this.transport||this.listings.get(e)!==s||(this.listings=new Map(this.listings).set(e,{entities:[...s?.entities??[],...o.hits.map(l=>l.entity)],nextCursor:o.hasMore?o.nextCursor:null,options:t}))},()=>i===this.transport)}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let t=++this.searches,i=this.transport,s=this.text,o=e?this.hits:null;if(!s||!i){this.hits=null,this.only=null,this.chips=[],this.error="";return}e||this.loadChips(t,i,s),await this.attempt(async()=>{let l=await i.search(s,{domain:this.domain||void 0,objectType:this.only?.objectType,objectSubtype:this.only?.objectSubtype,maxResults:No,cursor:o?.nextCursor??void 0});t===this.searches&&(!l.hits.length&&!o&&this.loadScope(i),this.hits={similar:l.hits.length>0&&l.hits.every(c=>c.similar)&&(o?.similar??!0),entities:[...o?.entities??[],...l.hits.map(c=>c.entity)],nextCursor:l.hasMore?l.nextCursor:null,run:t})},()=>t===this.searches)}async loadChips(e,t,i){try{let[s,o]=await Promise.all([t.objectTypes(i),t.objectSubtypes(i)]);if(e!==this.searches)return;let l=v=>v.filter(g=>!this.domain||g.domain===this.domain),c=new Map,h=(v,g,f)=>{let x=Ye(v,f),$=c.get(x)??{objectType:v,objectSubtype:f,count:0};c.set(x,{...$,count:$.count+g})};for(let v of l(s)){let g=o.filter(f=>f.domain===v.domain&&f.objectType===v.objectType);(!Me.has(v.objectType)||v.count>g.reduce((f,x)=>f+x.count,0))&&h(v.objectType,v.count)}for(let v of l(o))Me.has(v.objectType)&&h(v.objectType,v.count,v.objectSubtype);this.chips=[...c.values()].sort((v,g)=>+!Me.has(v.objectType)-+!Me.has(g.objectType))}catch{e===this.searches&&(this.chips=[])}}async loadScope(e){try{this.scope=_e((await e.stats()).cacheSyncedScope)}catch{this.scope=""}}narrow(e){this.only=e,this.runSearch()}onInput(){this.text=this.input.value.trim(),this.only=null,clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),Po)}toggle(e,t){let i=new Set(this.toggled);i.delete(e)||i.add(e),this.toggled=i,t&&i.has(e)&&!this.listings.has(e)&&t()}onKeyDown(e){let t=[...this.renderRoot.querySelectorAll("[data-item]")],i=e.composedPath()[0],s=t.indexOf(i),{key:o}=e;if(o==="ArrowDown")t[Math.min(s+1,t.length-1)]?.focus();else if(o==="ArrowUp"&&s>=0)(t[s-1]??this.input).focus();else if(o==="Enter"&&i===this.input)this.timer!==void 0?this.runSearch():this.hits?.run===this.searches&&this.hits.entities[0]&&B(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&i.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&i.getAttribute("aria-expanded")==="true")i.click();else return;e.preventDefault()}renderRow(e,t,i=!1){let s={name:"entity",id:e.id},{title:o,detail:l,mono:c}=ie(e.technicalName,e.displayName);return a`<a
      class="item row level-${t}"
      data-item
      href=${P(s)}
      aria-current=${e.id===this.selectedId?"page":d}
      @click=${h=>I(this,h,s)}
    >
      <span class="line">
        <span class="label ${c?"mono":""}">${o}</span>
        ${i?a`<erpl-type-badge code=${Ye(e.objectType,e.objectSubtype)}></erpl-type-badge>`:d}
        ${e.isCurated?a`<span class="curated" title="Curated: has business context">Curated</span>`:d}
      </span>
      ${l?a`<span class="meta" title=${l}>${l}</span>`:d}
    </a>`}renderMore(e,t){return a`<button class="item more level-${e}" data-item @click=${t}>Show more</button>`}renderNode(e,t,i,s,o,l,c=""){return a`<button
      class="item node level-${s}"
      data-item
      aria-expanded=${String(o)}
      @click=${()=>this.toggle(e,l)}
    >
      <span class="name">${t}${c&&c!==t?a` <span class="meta code">${c}</span>`:d}</span><span class="meta">${i}</span>
    </button>`}renderListing(e,t,i,s){let o=this.listings.get(e);if(!o)return d;let l=s?o.entities.filter(s):o.entities;return a`${l.map(c=>this.renderRow(c,i))}
    ${o.nextCursor!==null?this.renderMore(i,()=>this.loadRows(e,t)):d}`}renderType({domain:e,objectType:t,count:i}){let s=`${e}/${t}`,o=this.toggled.has(s),l={domain:e,objectType:t},c=this.subtypes.filter(g=>g.domain===e&&g.objectType===t).sort((g,f)=>On(t,g.objectSubtype,f.objectSubtype)),h=i>c.reduce((g,f)=>g+f.count,0),v=h?()=>this.loadRows(s,l):void 0;return a`${this.renderNode(s,En(t),i,1,o,v,t)}
    ${o?a`${c.map(g=>{let f=`${s}/${g.objectSubtype}`,x={...l,objectSubtype:g.objectSubtype},$=this.toggled.has(f);return a`${this.renderNode(f,Nn(t,g.objectSubtype)??g.objectSubtype,g.count,2,$,()=>this.loadRows(f,x),g.objectSubtype)}
          ${$?this.renderListing(f,x,3):d}`})}
        ${h?this.renderListing(s,l,2,g=>!g.objectSubtype):d}`:d}`}renderTree(){if(!this.types)return d;let e=this.types.filter(t=>!this.domain||t.domain===this.domain);return e.length?[...new Set(e.map(t=>t.domain))].map(t=>{let i=e.filter(l=>l.domain===t),s=!this.toggled.has(t),o=i.reduce((l,c)=>l+c.count,0);return a`${this.renderNode(t,t,o,0,s)}
      ${s?i.map(l=>this.renderType(l)):d}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderChips(){if(this.chips.length<2&&!this.only)return d;let e=(t,i)=>t?.objectType===i.objectType&&t?.objectSubtype===i.objectSubtype;return a`<div class="chips" role="group" aria-label="Narrow to a type">
      <button type="button" aria-pressed=${String(!this.only)} @click=${()=>this.narrow(null)}>All</button>
      ${this.chips.map(t=>a`<button type="button" aria-pressed=${String(e(this.only,t))}
          @click=${()=>this.narrow(t)}>${Ye(t.objectType,t.objectSubtype)} ${t.count}</button>`)}
    </div>`}renderNoHits(){return a`<div class="note">
      <p>Nothing matches “${this.text}”.</p>
      <ul class="tips">
        <li>Search finds technical names by any part, words of descriptions, business context and field
          texts, and close misspellings.</li>
        <li>Try part of the technical name, fewer words, or another word.</li>
        <li>Or clear the box and browse the tree.</li>
      </ul>
      ${this.scope?a`<p>Only what was synced is here: ${this.scope}.</p>`:d}
    </div>`}renderHits(e){return a`${this.renderChips()}
    ${e.similar?a`<p class="note">No exact match for “${this.text}”. Similar names:</p>`:d}
    ${e.entities.length?e.entities.map(t=>this.renderRow(t,0,!0)):this.renderNoHits()}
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
            <a href=${P({name:"discover"})} @click=${e=>I(this,e,{name:"discover"})}>All domains</a>
          </div>`:d}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};M.styles=[S,T`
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
    `],p([y({attribute:"selected-id"})],M.prototype,"selectedId",2),p([y()],M.prototype,"domain",2),p([y()],M.prototype,"query",2),p([y({attribute:!1})],M.prototype,"reveal",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],M.prototype,"transport",2),p([b()],M.prototype,"types",2),p([b()],M.prototype,"subtypes",2),p([b()],M.prototype,"toggled",2),p([b()],M.prototype,"listings",2),p([b()],M.prototype,"text",2),p([b()],M.prototype,"hits",2),p([b()],M.prototype,"only",2),p([b()],M.prototype,"chips",2),p([b()],M.prototype,"scope",2),p([b()],M.prototype,"error",2),p([Gr("input")],M.prototype,"input",2),M=p([C("erpl-catalog-explorer")],M);var Be=class extends _{willUpdate(n){n.has("transport")&&this.load()}async load(){this.stats=void 0;try{this.stats=await this.transport?.stats()}catch{}}render(){let n=this.stats,e=_e(n?.cacheSyncedScope);return a`
      <p class="muted">Select an object to see its details.</p>
      <p>This catalog is a local, read-only copy of the metadata of your SAP system: what each object is,
        where its data comes from, what uses it, and the business context added here.</p>
      ${n?a`<p class="muted">${n.entityCount} objects${n.systemSid?` from ${n.systemSid}`:""}${e?` · synced: ${e}`:d}</p>`:d}
      <erpl-section-label text="Glossary"></erpl-section-label>
      <dl>
        ${fr.map(t=>a`<dt><erpl-type-badge code=${t.code}></erpl-type-badge></dt><dd>${t.meaning}</dd>`)}
      </dl>`}};Be.styles=[S,T`
      :host { max-width: 640px; padding: var(--space-page-padding); }
      p { margin-bottom: var(--space-sm); }
      erpl-section-label { margin: var(--space-lg) 0 var(--space-xs); }
      dl { display: grid; grid-template-columns: 80px minmax(0, 1fr); gap: var(--space-xs) var(--space-sm); margin: 0; }
      dd { margin: 0; color: var(--ink-muted); }
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],Be.prototype,"transport",2),p([b()],Be.prototype,"stats",2),Be=p([C("erpl-catalog-start")],Be);var Io=320,Mo=1100,oe=class extends _{constructor(){super();this.selectedId="";this.domain="";this.browsing=!1;this.explorer=new pe({name:"width.explorer",initial:276,min:200,max:()=>Math.min(560,this.room-(window.innerWidth>=Mo?this.rail.min:0))});this.rail=new pe({name:"width.rail",initial:300,min:220,max:()=>Math.min(window.innerWidth*.6,this.room-(this.explorer.collapsed?0:this.explorer.size))});new xe(this,[this.explorer,this.rail]),this.addEventListener(Rt,e=>this.shown=e.detail)}get room(){return(this.clientWidth||window.innerWidth)-Io-2}willUpdate(e){e.has("selectedId")&&(this.browsing=!1)}updated(){this.style.setProperty("--explorer-width",`${this.explorer.collapsed?0:this.explorer.size}px`),this.style.setProperty("--rail-width",`${this.rail.collapsed?0:this.rail.size}px`),this.toggleAttribute("data-explorer-collapsed",this.explorer.collapsed),this.toggleAttribute("data-rail-collapsed",this.rail.collapsed)}renderMissing(){let e={name:"discover"};return a`<a href=${P(e)} @click=${t=>I(this,t,e)}>Back to Discover</a>`}render(){let e=this.shown?.id===this.selectedId?this.shown.entity:void 0,t=e===null;return a`${this.selectedId?a`<button type="button" class="browse" aria-expanded=${String(this.browsing)}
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
      ${this.selectedId?a`<div class="detail ${t?"alone":""}">
            <main>
              <erpl-entity-page entity-id=${this.selectedId} .transport=${this.transport}>
                <div slot="missing">${this.renderMissing()}</div>
              </erpl-entity-page>
            </main>
            ${t?d:a`<erpl-splitter label="Resize details panel" pane="after" collapsible="details panel"
                  .panel=${this.rail} .now=${this.rail.size} .limit=${this.rail.max}></erpl-splitter><aside>
                  <erpl-entity-rail entity-id=${this.selectedId} .transport=${this.transport}></erpl-entity-rail>
                </aside>`}
          </div>`:a`<erpl-catalog-start class="home detail alone" .transport=${this.transport}></erpl-catalog-start>`}`}};oe.styles=[S,T`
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
        /* Its own height is the room it is given, so the rail's line can be as tall as what shows. */
        container-type: size;
      }
      /* The line stays the height of the visible area while page and rail scroll, its button with it. */
      .detail > erpl-splitter { position: sticky; top: 0; align-self: start; height: 100cqh; }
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
    `],p([y({attribute:"selected-id",reflect:!0})],oe.prototype,"selectedId",2),p([y()],oe.prototype,"domain",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],oe.prototype,"transport",2),p([b()],oe.prototype,"shown",2),p([b()],oe.prototype,"browsing",2),oe=p([C("erpl-discover")],oe);var $i=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"csv",title:"CSV",badge:"table",text:"One row per object, for a spreadsheet."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],wi=(r,n)=>r.includes(n)?r:[...r,n].sort($e);function ki(r,n,e=[]){let t=new Map,i={key:"all",name:"Whole catalog",kind:"all",sid:"",sids:[],domains:[],count:0,members:0},s=(l,c,h,v)=>{l.domains=wi(l.domains,c),h&&(l.sids=wi(l.sids,h)),l.sid=l.sids.length===1?l.sids[0]:"",l.count+=v,l.members+=v};for(let l of r){let c=m(l.domain)??"",h=m(l.system_sid)??"",v=typeof l.count=="number"?l.count:1;s(i,c,h,v);let g=m(l.package_or_infoarea);if(!g)continue;let f=c==="BW"?"infoarea":"package",x=`${f} ${n?h:""} ${g}`,$=t.get(x);$||t.set(x,$={key:x,name:g,kind:f,sid:"",sids:[],domains:[],count:0,members:0}),s($,c,h,v)}for(let l of e){let c=n?m(l.system_sid)??"":"",h=t.get(`${m(l.kind)} ${c} ${m(l.package_or_infoarea)}`);h&&typeof l.total=="number"&&typeof l.members=="number"&&(h.count+=l.total-l.members)}let o=[...t.values()].sort((l,c)=>$e(l.domains[0],c.domains[0])||$e(l.name,c.name)||$e(l.sid,c.sid));return i.count?[...o,i]:o}function _i(r){let n=r.next_cursor;return{hits:w(r.hits),next:r.has_more===!0&&typeof n=="number"?n:null}}var xi=r=>/^[\w./-]+$/.test(r)?r:`'${r.replaceAll("'","'\\''")}'`;function Ti(r,n,e){let t=r.kind==="infoarea"?"--infoarea":"--package";return`erpl-adt catalog build --sid ${xi(n||"<SID>")} ${t} ${xi(r.name)} --format ${e}`}var Lo=1e3,Cr=class{constructor(){this.lists=new Map;this.warnings=new Set}add(n){let e=JSON.parse(n);if(!D(e))throw new Error("the server sent no JSON document");this.head??=e;for(let[t,i]of Object.entries(e)){if(!Array.isArray(i)){this.head[t]||(this.head[t]=i);continue}if(t in this.head||(this.head[t]=[]),t==="warnings"){i.forEach(o=>this.warnings.add(String(o)));continue}let s=this.lists.get(t)??[];this.lists.set(t,s),i.length&&s.push(JSON.stringify(i).slice(1,-1))}}text(){let n=[...this.warnings].filter(t=>!(t.startsWith("tables is empty")&&this.lists.get("tables")?.length));return`{${Object.entries(this.head??{}).map(([t,i])=>{let s=t==="warnings"?JSON.stringify(n):Array.isArray(i)?`[${(this.lists.get(t)??[]).join(",")}]`:JSON.stringify(i);return`${JSON.stringify(t)}:${s}`}).join(",")}}`}};async function Ci(r,n,e,t){let i=n.format==="json"||n.format==="openmetadata",s=new Cr,o=[],l=0,c,h;for(;;){let v=await r({...n,...e&&{limit:Lo},...l&&{offset:l}});h??=v;let g=typeof v.entity_count=="number"?v.entity_count:void 0;g!==void 0&&(c=(c??0)+g);let f=v.truncated===!0&&e?v.next_offset:void 0,x=typeof f=="number"&&f>l;if(v.truncated===!0&&!x)throw new Error(`the server sent only ${c} of ${v.total_entities} objects; narrow the scope`);let $=String(v.text??"");if(!x&&!l?o.push($):i?s.add($):o.push(l?$.slice($.indexOf(`
`)+1):$),!x)break;l=f,t(c??l,Number(v.total_entities))}return{text:i&&l?s.text():o.join(""),filename:m(h.filename),mimeType:m(h.mime_type),count:c}}var jo=500,Bo={infoarea:"InfoArea",package:"Package",all:"all objects, also those without package or InfoArea"};function Fo(r,n,e){let t=URL.createObjectURL(new Blob([n],{type:e})),i=document.createElement("a");i.href=t,i.download=r,i.click(),setTimeout(()=>URL.revokeObjectURL(t))}var F=class extends _{constructor(){super(...arguments);this.entityId="";this.curation=!0;this.saving=!1;this.progress="";this.error="";this.bySystem=!1;this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async hits(e){if((await e.toolArguments?.("catalog_stats").catch(()=>[]))?.includes("scopes")){let o=await e.callTool("catalog_stats",{scopes:!0});return{hits:w(o.scopes),totals:w(o.scope_totals)}}let i=[],s;do{let o=_i(await e.callTool("catalog_search",{query:"",max_results:jo,cursor:s}));i.push(...o.hits),s=o.next??void 0}while(s!==void 0&&e===this.transport);return{hits:i}}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let{hits:t,totals:i}=await this.hits(e);if(e!==this.transport)return;let s=await e.toolArguments?.("catalog_export").catch(()=>[]);this.bySystem=!!s?.includes("system_sid");let o=ki(t,this.bySystem,i);await this.preselect(e,o),this.scopes=o}catch(t){e===this.transport&&(this.error=t instanceof Error?t.message:String(t))}}async preselect(e,t){if(this.entityId)try{let i=await e.getEntity(this.entityId),s=i?.domain==="BW"?"infoarea":"package",o=i&&t.find(l=>l.name===i.packageOrInfoarea&&l.kind===s);o&&(this.selected=o.key)}catch{}}async download(e){let t=this.transport;if(!(!t||this.saving)){this.saving=!0,this.outcome=void 0;try{let i=this.format,s=await t.toolArguments?.("catalog_export").catch(()=>[]),o=i!=="mermaid"&&!!s?.includes("limit")&&s.includes("offset"),l=await Ci($=>t.callTool("catalog_export",$),{...e.kind!=="all"&&{scope:{[e.kind]:e.name}},...this.bySystem&&e.kind!=="all"&&e.sid&&{system_sid:e.sid},format:i,include_curation:this.curation,max_chars:0},o,($,N)=>this.progress=` ${$} of ${N}`),c=l.count,h=e.kind==="all"?"catalog":`catalog-${e.name}`,v=l.filename??`${h}.${i}`,g=l.text,f=v;t.saveFile?f=await t.saveFile(v,g):Fo(v,g,l.mimeType??"text/plain");let x=c===void 0?"":` with ${c} ${c===1?"object":"objects"}`;this.outcome=f===null?{ok:!0,text:"Not saved"}:{ok:!0,text:`Saved ${f}${x}`}}catch(i){let s=i instanceof Error?i.message:String(i);this.outcome={ok:!1,text:/unknown tool|tool not found/i.test(s)?"This server cannot export the catalog itself; update erpl-adt, or use the command below.":`Export failed: ${s}`}}finally{this.saving=!1,this.progress=""}}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,t){let i=new Set(e.flatMap(s=>s.sids)).size>1;return a`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${e.map(s=>a`<label class="scope ${s.kind==="all"?"whole":""}">
            <input
              type="radio"
              name="scope"
              .value=${s.key}
              .checked=${s.key===t.key}
              @change=${()=>{this.selected=s.key,this.copied="no",this.outcome=void 0}}
            />
            <span class="name ${s.kind==="all"?"":"mono"}">${s.name}</span>
            <span class="meta">${Bo[s.kind]}</span>
            <span class="meta">${s.domains.join(", ")}</span>
            <span class="meta">${s.count} ${s.count===1?"object":"objects"}${s.count>s.members?`, ${s.members} listed in it`:""}</span>
            ${i?a`<span class="meta mono">${s.sid||(s.sids.length>1?"all systems":"")}</span>`:d}
          </label>`)}
      </div>
    </section>`}renderFormats(){return a`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${$i.map(e=>a`<label class="tile">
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
    </section>`}noTables(e){return this.format==="openmetadata"&&!e.domains.some(t=>t==="DDIC"||t==="CDS")}renderDownload(e){let t=this.noTables(e);return a`<section>
      <erpl-section-label text="Download"></erpl-section-label>
      <label class="curation">
        <input type="checkbox" .checked=${this.curation}
          @change=${i=>this.curation=i.target.checked} />
        Include business context (definitions, owners, confidentiality)
      </label>
      <div class="go">
        <button type="button" class="download primary" ?disabled=${t||this.saving}
          @click=${()=>void this.download(e)}>${this.saving?`Exporting…${this.progress}`:"Download"}</button>
        ${this.outcome?a`<span role=${this.outcome.ok?"status":"alert"} class=${this.outcome.ok?"muted":"warn"}>
              ${this.outcome.text}</span>`:d}
      </div>
      ${t?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:d}
    </section>`}renderCommand(e){if(this.format==="csv"||e.kind==="all")return d;let t=e.sid||this.typedSid,i=Ti(e,t,this.format);return a`<section>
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
        <button type="button" class="primary" ?disabled=${!t} @click=${()=>this.copy(i)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:d}
      <p class="note meta">
        This reads the system again and leaves out what was added here. Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let e=this.scopes,t=e?.find(i=>i.key===this.selected)??e?.[0];return a`
      <erpl-page-header title="Export" subtitle="Download what the catalog holds"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${e&&t?[this.renderScopes(e,t),this.renderFormats(),this.renderDownload(t),this.renderCommand(t)]:d}
      ${e&&!t?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:d}
      ${this.transport&&!e&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};F.styles=[S,G,T`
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
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],F.prototype,"transport",2),p([y({attribute:"entity-id"})],F.prototype,"entityId",2),p([b()],F.prototype,"curation",2),p([b()],F.prototype,"saving",2),p([b()],F.prototype,"progress",2),p([b()],F.prototype,"outcome",2),p([b()],F.prototype,"scopes",2),p([b()],F.prototype,"error",2),p([b()],F.prototype,"selected",2),p([b()],F.prototype,"format",2),p([b()],F.prototype,"typedSid",2),p([b()],F.prototype,"copied",2),F=p([C("erpl-feed-export")],F);var zo="(prefers-color-scheme: dark)",Si=["row","column","free","key_figure","characteristic","time_characteristic","unit","navigation_attribute"],qo={row:"Rows",column:"Columns",free:"Free characteristics",key_figure:"Key figures",characteristic:"Characteristics",time_characteristic:"Time characteristics",unit:"Units",navigation_attribute:"Navigation attributes"},Uo=[{value:"both",label:"Both ways"},{value:"up",label:"Where it comes from"},{value:"down",label:"Where it goes"}],Jt=r=>ie(r.technicalName,r.displayName).title,W=class extends _{constructor(){super(...arguments);this.entityId="";this.field="";this.direction="both";this.failure="";this.typed="";this.request=0;this.entityRequest=0;this.onScheme=()=>void this.load()}connectedCallback(){super.connectedCallback(),this.scheme=window.matchMedia?.(zo),this.scheme?.addEventListener("change",this.onScheme)}disconnectedCallback(){this.scheme?.removeEventListener("change",this.onScheme),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.loadEntity(),["entityId","field","direction","transport"].some(t=>e.has(t))&&(this.picture=void 0,this.failure="",this.load())}async loadEntity(){let e=++this.entityRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let t=await this.transport.getEntity(this.entityId);e===this.entityRequest&&(this.entity=t)}catch{e===this.entityRequest&&(this.entity=null)}}async load(){let e=++this.request,{transport:t,entityId:i,field:s,direction:o}=this;if(!(!t||!i||!s))try{let l=await t.fieldLineageDiagram(i,s,{direction:o,variant:_r()});if(e!==this.request)return;let c=l.renderer!=="none"&&l.svg?Lt(l.svg):null;this.picture={diagram:l,svg:c?this.prepare(c,l):null}}catch(l){e===this.request&&(this.failure=H(l))}}prepare(e,t){let i=Number.parseFloat(e.getAttribute("width")??"")||0;e.removeAttribute("height"),e.setAttribute("width","100%"),i&&(e.style.maxWidth=`${i}px`),e.setAttribute("role","group"),e.setAttribute("aria-label",e.getAttribute("data-summary")??"Field lineage diagram");let s=new Map(t.nodes.map(o=>[o.id,o]));for(let o of e.querySelectorAll("rect[data-node]")){let l=s.get(o.getAttribute("data-node"));l&&(o.setAttribute("tabindex","0"),o.setAttribute("role","link"),o.setAttribute("aria-label",`${l.field} in ${Jt(l)}, ${l.subtype||l.objectType}. Open the object`))}for(let o of e.querySelectorAll("polyline.dp-edge"))o.setAttribute("aria-hidden","true");return e}choose(e){let t=e.trim();t&&(this.field=t,B(this,{name:"relate",id:this.entityId,lens:"fields",field:t}))}openNode(e){let t=e.target.closest("rect[data-node]")?.getAttribute("data-node"),i=this.picture?.diagram.nodes.find(s=>s.id===t);i&&(e.preventDefault(),B(this,{name:"entity",id:i.entityId}))}onCanvasKey(e){(e.key==="Enter"||e.key===" ")&&this.openNode(e)}renderPicker(){let e=this.entity?.fields??[],t=new Map;for(let o of e){let l=o.role??"";t.has(l)||t.set(l,[]),t.get(l).includes(o.name)||t.get(l).push(o.name)}let i=[...t.keys()].sort((o,l)=>{let c=Si.indexOf(o),h=Si.indexOf(l);return(c<0?99:c)-(h<0?99:h)}),s=e.some(o=>o.name===this.field);return a`<div class="pick">
      ${e.length?a`<label>Field
            <select aria-label="Field to trace" @change=${o=>this.choose(o.target.value)}>
              <option value="" ?selected=${!this.field} disabled>Pick a field…</option>
              ${!s&&this.field?a`<option selected value=${this.field}>${this.field}</option>`:d}
              ${i.map(o=>a`<optgroup label=${qo[o]??(o?X(o):"Fields")}>
                ${t.get(o).map(l=>a`<option value=${l} ?selected=${l===this.field}>${l}</option>`)}
              </optgroup>`)}
            </select></label>`:a`<form @submit=${o=>{o.preventDefault(),this.choose(this.typed)}}><label>Field <input aria-label="Field to trace" placeholder="Field name" .value=${this.typed||this.field}
            @input=${o=>this.typed=o.target.value} /></label>
            <button type="submit">Trace</button></form>`}
      <div class="ways" role="group" aria-label="Direction">
        ${Uo.map(o=>a`<button type="button" aria-pressed=${String(o.value===this.direction)}
          @click=${()=>this.direction=o.value}>${o.label}</button>`)}
      </div>
    </div>`}link(e,t){return a`<a href=${P(e)} @click=${i=>I(this,i,e)}>${t}</a>`}rule(e){let t=Ft[e.rule];return a`<div class=${e.changes?"changes":""}>${t?a`<span class="sign" aria-hidden="true">${t}</span>`:d}${zt(e.rule)}${e.changes?a`<span class="meta"> · changes the value</span>`:d}</div>
      ${e.formula?a`<div class="mono">${e.formula}</div>`:d}
      ${e.constant!==null?a`<div>Constant <span class="mono">${e.constant||"(empty)"}</span></div>`:d}`}renderTable(e){let t=new Map(e.nodes.map(o=>[o.id,o])),i=[...e.nodes].sort((o,l)=>o.depth-l.depth||o.technicalName.localeCompare(l.technicalName)),s=o=>o===0?"Start":o<0?`${-o} up`:`${o} down`;return a`<table aria-label="Hops of ${e.field}">
      <thead><tr><th scope="col">Step</th><th scope="col">Object</th><th scope="col">Field</th>
        <th scope="col">Comes from</th><th scope="col">Rule</th></tr></thead>
      <tbody>${i.map(o=>{let l=e.edges.filter(v=>v.toId===o.id),c=e.constants.filter(v=>v.toId===o.id),h=o.depth===0;return a`<tr class=${h?"start":""}>
          <td>${s(o.depth)}</td>
          <td>${this.link({name:"entity",id:o.entityId},Jt(o))} <span class="type">${o.subtype||o.objectType}</span></td>
          <td>${h?a`<span class="mono">${o.field}</span>`:a`<button class="link" title="Trace ${o.field} in ${Jt(o)}"
                @click=${()=>B(this,{name:"relate",id:o.entityId,lens:"fields",field:o.field})}>${o.field}</button>`}</td>
          <td>${c.map(v=>a`<div>Constant <span class="mono">${v.constant||"(empty)"}</span></div>`)}${l.length?l.map(v=>{let g=t.get(v.fromId);return a`<div><span class="mono">${g?.field??v.fromId}</span>${g?a` <span class="type">in ${Jt(g)}</span>`:d}</div>`}):c.length?d:a`<span class="meta">${o.depth<0||h&&this.direction!=="down"?"origin: no mapping leads further":"—"}</span>`}</td>
          <td>${c.length?a`<div class="changes"><span class="sign" aria-hidden="true">1</span>Constant</div>`:d}${l.map(v=>this.rule(v))}</td>
        </tr>`})}</tbody>
    </table>`}renderTrace(){if(this.failure)return a`<p class="error" role="alert">Could not trace this field: ${this.failure}</p>`;if(!this.field)return a`<p class="note">Pick a field to see where its value comes from and where it goes.</p>`;let e=this.picture;if(!e)return a`<p class="meta">Loading…</p>`;let{diagram:t,svg:i}=e;return a`
      ${i?a`<div class="canvas" @click=${this.openNode} @keydown=${this.onCanvasKey}>${i}</div>
          <div class="legend" aria-label="Key">
            <span><span class="thin"></span> passed on</span><span><span class="thick"></span> value changed</span>
            <span><span class="sign">=</span>copied</span><span><span class="sign">N</span>renamed</span>
            <span><span class="sign">ƒ</span>formula</span><span><span class="sign">1</span>constant</span>
            <span>Select a box to open its object</span>
          </div>`:a`<p class="meta note">No picture: ${t.reason??"the server sent none"}. The hops are listed below.</p>`}
      ${t.note?a`<p class="note">${t.note}</p>`:d}
      ${t.truncated?a`<p class="note">The way goes on beyond what is shown.</p>`:d}
      ${this.renderTable(t)}`}render(){return this.entityId?a`${this.renderPicker()}${this.renderTrace()}`:d}};W.styles=[S,T`
      :host { display: block; }
      .pick { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xs); margin-bottom: var(--space-sm); }
      select, input { height: 28px; padding: 0 6px; border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); color: var(--ink); font: inherit; max-width: 100%; }
      button { height: 28px; padding: 0 var(--space-sm); border: 1px solid var(--line-strong); border-radius: var(--radius-sm);
        background: var(--canvas-bg); color: var(--ink); font: inherit; cursor: pointer; }
      button:hover { background: var(--inset-bg); }
      button[aria-pressed='true'] { border-color: var(--primary); color: var(--primary); font-weight: 600; }
      .ways { display: flex; gap: var(--space-xxs); margin-left: auto; }
      .canvas { overflow: auto; max-height: var(--erpl-graph-max-height, 75vh); border: 1px solid var(--line);
        border-radius: var(--radius-sm); }
      .canvas > svg { display: block; height: auto; margin: 0 auto; }
      .dp-node-badge { font-size: 10px; }
      rect[data-node] { cursor: pointer; }
      rect[data-node]:hover { stroke: var(--primary); stroke-width: 2px; }
      rect[data-node]:focus-visible { outline: none; stroke: var(--primary); stroke-width: 4px; }
      .legend { display: flex; flex-wrap: wrap; gap: var(--space-sm); margin: var(--space-xs) 0; color: var(--ink-muted);
        font-size: var(--text-meta-size); }
      .legend .thin, .legend .thick { display: inline-block; width: 24px; vertical-align: middle; border-top: 2px solid var(--primary); }
      .legend .thick { border-top-width: 5px; }
      .sign { display: inline-block; min-width: 1.4em; padding: 0 3px; margin-right: 4px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-xs); text-align: center; font-family: var(--font-mono); font-size: var(--text-meta-size); }
      .changes .sign { border-color: var(--primary); color: var(--primary); font-weight: 700; }
      table { width: 100%; border-collapse: collapse; margin-top: var(--space-sm); }
      th { text-align: left; font-weight: 600; color: var(--ink-muted); font-size: var(--text-meta-size);
        padding: 4px 8px 4px 0; border-bottom: 1px solid var(--line); }
      td { padding: 5px 8px 5px 0; vertical-align: top; border-bottom: 1px solid var(--line); overflow-wrap: anywhere; }
      tr.start td { background: var(--primary-soft); }
      .type { color: var(--ink-subtle); font-size: var(--text-meta-size); }
      .link { all: unset; cursor: pointer; color: var(--primary); font-family: var(--font-mono); font-size: var(--text-mono-size); }
      .link:hover { text-decoration: underline; }
      .link:focus-visible { outline: 2px solid var(--primary); outline-offset: 2px; }
      .note { color: var(--ink-muted); margin: var(--space-xs) 0; }
      .error { color: var(--danger); }
    `],p([y({attribute:"entity-id"})],W.prototype,"entityId",2),p([y()],W.prototype,"field",2),p([y()],W.prototype,"direction",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],W.prototype,"transport",2),p([b()],W.prototype,"entity",2),p([b()],W.prototype,"picture",2),p([b()],W.prototype,"failure",2),p([b()],W.prototype,"typed",2),W=p([C("erpl-field-lineage")],W);var Ze=(r,n,e=!1)=>n?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${r}</span>`:a`<span class=${e?"mono":""}>${r}</span>`,Sr=r=>({rows:je(r),last:Tr,lastHeader:"Relationship"});function Kt(r,n,e){let t=new Map;for(let i of r){let s=n==="from"?i.fromId:i.toId;t.set(s,Math.min(t.get(s)??1/0,i.depth??0))}return je(r.map(i=>({edge:i,side:n}))).map(i=>({row:i,hops:e(t.get(i.id))}))}function Ar(r){let n=new Map(r.map(({row:e,hops:t})=>[e,t]));return{rows:[...n.keys()],last:e=>n.get(e),lastHeader:"Hops"}}var Ai=r=>Ar(Kt(r,"from",String)),Ri=r=>Ar(Kt(r,"to",String)),Ei=(r,n)=>Ar([...Kt(r,"from",e=>`${e} up`),...Kt(n,"to",e=>`${e} down`)]);function Oi(r,n,e,t){let i=e?r.rows.filter(s=>Vt(s,n,e)):r.rows;return{header:["Name","Type","Description",r.lastHeader],columns:[3,1,4,2],rows:ut(i,n).map(s=>{let o=s.name===null?"Not in the catalog":ke(s)===s.name?s.title??"":s.name;return{id:`${s.side} ${s.id}`,cells:[Ze(ke(s),s.unsure,s.name!==null),Ze(a`<erpl-type-badge code=${Le(s,n)}></erpl-type-badge>`,s.unsure),Ze(o,s.unsure),Ze(r.last(s),s.unsure)],...s.name===null?{}:{onClick:()=>t(s.id)}}})}}function Ni(r){return{header:["Field","Formula"],columns:[1,3],rows:r.map(n=>({id:n.name,cells:[Ze(n.name,!1,!0),Ze(n.formula,!1,!0)]}))}}var Vo=8,Rr={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},upstream:{label:"Upstream",empty:"Nothing upstream of this entity"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},lineage:{label:"Lineage",empty:"No data flow is recorded for this entity"},fields:{label:"Field lineage",empty:""},drivers:{label:"Drivers",empty:"No calculated fields"}},mt=r=>r.out!==null||r.in!==null,Ho={graph:"Graph",table:"Table"},j=class extends _{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.view="";this.direction="both";this.field="";this.depth=5;this.failure="";this.moreFailure="";this.loadingMore=!1;this.subtypes=new Map;this.needle="";this.users="";this.headerRequest=0;this.request=0}get current(){return ge.includes(this.lens)?this.lens:"used-by"}get isFlow(){return this.current==="upstream"||this.current==="downstream"||this.current==="lineage"}get shownAs(){return this.view==="table"?"table":"graph"}willUpdate(e){let t=e.has("entityId")||e.has("transport");t&&this.loadEntity(),(t||["lens","direction","depth"].some(i=>e.has(i)))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let t=await this.transport.getEntity(this.entityId);if(e!==this.headerRequest)return;this.entity=t,t&&De(this,be,{title:t.technicalName})}catch{}}async fetch(e,t){let i=this.entityId;switch(t){case"used-by":case"depends-on":return{lens:t,...await this.page(e,t)};case"upstream":return{lens:t,lineage:await e.lineage(i,{maxDepth:this.depth,direction:"up"})};case"downstream":return{lens:t,lineage:await e.lineage(i,{maxDepth:this.depth})};case"lineage":{let s=c=>this.direction==="both"||this.direction===c?e.lineage(i,{maxDepth:this.depth,...c==="up"&&{direction:c}}):Promise.resolve(null),[o,l]=await Promise.all([s("up"),s("down")]);return{lens:t,up:o,down:l}}case"drivers":return{lens:t,fields:await e.driverTree(i)};case"fields":return{lens:t}}}async page(e,t,i){let s=this.entityId,o={edges:[],hasMore:!1,nextCursor:null},l=(v,g)=>g===null?Promise.resolve(o):v(g),c=i,h=[];do{let[v,g]=await Promise.all([l(f=>e.edgesFrom(s,f===void 0?{}:{cursor:f}),c?.out),l(f=>e.edgesTo(s,f===void 0?{}:{cursor:f}),c?.in)]);c={out:v.nextCursor,in:g.nextCursor},h=It(t,v.edges,g.edges)}while(!h.length&&mt(c));return{neighbors:h,next:c}}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,this.needle="",this.users="",!(!this.transport||!this.entityId))try{let t=await this.fetch(this.transport,this.current);if(e!==this.request)return;this.data=t,this.complete(this.transport,t,e)}catch(t){e===this.request&&(this.failure=H(t))}}listed(e){switch(e.lens){case"used-by":case"depends-on":return Sr(e.neighbors);case"upstream":return Ai(e.lineage.chain);case"downstream":return Ri(e.lineage.chain);case"lineage":return Ei(e.up?.chain??[],e.down?.chain??[]);case"drivers":case"fields":return null}}async complete(e,t,i){let s=await Ht(e,this.listed(t)?.rows??[]);if(i===this.request&&s.size&&(this.subtypes=new Map([...this.subtypes,...s])),!(t.lens!=="downstream"||t.lineage.chain.length))try{let{neighbors:o,next:l}=await this.page(e,"used-by");i===this.request&&(this.users=`${Sr(o).rows.length}${mt(l)?"+":""}`)}catch{}}async loadMore(){let e=this.data;if(!this.transport||!e||!("neighbors"in e)||!mt(e.next)||this.loadingMore)return;let t=this.request;this.loadingMore=!0,this.moreFailure="";try{let i=await this.page(this.transport,e.lens,e.next);if(t!==this.request)return;this.data={lens:e.lens,neighbors:[...e.neighbors,...i.neighbors],next:i.next},this.complete(this.transport,this.data,t)}catch(i){t===this.request&&(this.moreFailure=H(i))}t===this.request&&(this.loadingMore=!1)}show(e,t=this.view){this.lens=e,this.view=t,B(this,{name:"relate",id:this.entityId,lens:e,...t&&{view:t}})}async onViewKey(e){e.key!=="ArrowRight"&&e.key!=="ArrowLeft"||(e.preventDefault(),e.stopPropagation(),this.show(this.current,this.shownAs==="graph"?"table":"graph"),await this.updateComplete,this.renderRoot.querySelector('.views [aria-selected="true"]')?.focus())}async onTabKey(e){let t=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!t)return;e.preventDefault();let i=ge[(ge.indexOf(this.current)+t+ge.length)%ge.length];this.show(i),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return d;let t={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${P(t)} @click=${i=>I(this,i,t)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){if(e.lens==="drivers")return Ni(e.fields);if(e.lens==="fields")return{header:[],columns:[],rows:[]};let t=i=>B(this,{name:"entity",id:i});return Oi(this.listed(e),this.subtypes,this.needle,t)}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:d;let t=this.table(e),s=this.listed(e)?.rows.length??0,o="neighbors"in e&&mt(e.next);return a`
      ${s>Vo?a`<input type="search" aria-label="Filter the list" placeholder="Filter ${o?`the ${s} loaded`:s} by name or type"
            .value=${this.needle} @input=${l=>this.needle=l.target.value} />`:d}
      ${Nt(e.lens,a`<erpl-divided-table .header=${t.header} .columns=${t.columns} .rows=${t.rows}
          empty-text=${this.needle?o?`No match in the ${s} loaded`:"No match":Rr[e.lens].empty}></erpl-divided-table>`)}
      ${this.users?a`<p class="after">No data flows on from here.
            <button type="button" class="link" @click=${()=>this.show("used-by")}>See Used by (${this.users})</button></p>`:d}
      ${(e.lens==="upstream"||e.lens==="downstream")&&e.lineage.truncated||e.lens==="lineage"&&(e.up?.truncated||e.down?.truncated)?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:d}
      ${"neighbors"in e&&mt(e.next)?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:d}
          </div>`:d}
    `}renderViews(){return this.isFlow?a`<div class="views" role="tablist" aria-label="View" @keydown=${this.onViewKey}>
      ${dr.map(e=>a`<button role="tab" aria-selected=${String(e===this.shownAs)}
          tabindex=${e===this.shownAs?"0":"-1"} @click=${()=>this.show(this.current,e)}>
          ${Ho[e]}</button>`)}
    </div>`:d}renderPanel(){return this.current==="fields"?a`<erpl-field-lineage entity-id=${this.entityId} field=${this.field} .transport=${this.transport}></erpl-field-lineage>`:!this.isFlow||this.shownAs==="table"?this.renderLens():a`<erpl-lineage-graph resizable entity-id=${this.entityId} depth=${this.depth}
      direction=${this.current==="downstream"?"down":this.current==="upstream"?"up":this.direction} .transport=${this.transport}>
      <div slot="fallback">${this.renderLens()}</div>
    </erpl-lineage-graph>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar">
        <div role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
          ${ge.map(t=>a`<button role="tab" aria-selected=${String(t===e)}
              tabindex=${t===e?"0":"-1"} @click=${()=>this.show(t)}>${Rr[t].label}</button>`)}
        </div>
        ${this.renderViews()}
      </div>
      <div role="tabpanel" aria-label=${Rr[e].label}>${this.renderPanel()}</div>
    `}};j.styles=[S,T`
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
    `],p([y({attribute:"entity-id"})],j.prototype,"entityId",2),p([y()],j.prototype,"lens",2),p([y()],j.prototype,"view",2),p([y()],j.prototype,"direction",2),p([y()],j.prototype,"field",2),p([y({type:Number})],j.prototype,"depth",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],j.prototype,"transport",2),p([b()],j.prototype,"entity",2),p([b()],j.prototype,"data",2),p([b()],j.prototype,"failure",2),p([b()],j.prototype,"moreFailure",2),p([b()],j.prototype,"loadingMore",2),p([b()],j.prototype,"subtypes",2),p([b()],j.prototype,"needle",2),p([b()],j.prototype,"users",2),j=p([C("erpl-relationships")],j);function Jo(r){let n=Pe(r);return n?`${St(n,new Date)} ${lt(r)}`:r}function Pi(r,n){if(r==="ok"||r==="")return d;let e=r.charAt(0).toUpperCase()+r.slice(1);return a`<erpl-pill slot=${n??d} kind="warning">${e}</erpl-pill>`}var Di=r=>r.finishedAt||r.startedAt,Te=class extends _{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[t,i]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:t,runs:i})}catch(t){e===this.transport&&(this.error=t instanceof Error?t.message:String(t))}}renderStrip(e){let t=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${t.map(([i,s,o])=>a`<div class="stat">
          <div class="caps">${i.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${s}</div>
        </div>`)}
    </div>`}warningCount({warnings:e,warningCount:t}){return t?a`<span style="color:var(--warning-ink);font-weight:600">${t}
      ${t===1?"warning":"warnings"}</span>`:d}notes({warnings:e,warningCount:t,incompleteScopes:i}){let s=t-e.length;if(!(!e.length&&!i.length))return a`${e.map(o=>a`<div>${o.count>1?`${o.count} × `:""}${o.message}</div>`)}
    ${s>0?a`<div>${s} more not listed</div>`:d}
    ${i.length?a`<div>Not read completely: ${i.map(_e).join(" · ")}</div>`:d}`}renderRuns(e){let t=e.map(i=>({id:i.id,detail:this.notes(i),cells:[a`<span class="mono">${ce(Di(i))}</span>`,a`<span title=${i.scope}>${_e(i.scope)}</span>`,a`<span class="muted">${i.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${Qr(i)}</span>${Pi(i.status)}${this.warningCount(i)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[3,3,2,4]}
        .rows=${t}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${Jo(Di(e))} · ${_e(e.scope)}`:""}>
        ${e?Pi(e.status,"pill"):d}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:d}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};Te.styles=[S,G,T`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],Te.prototype,"transport",2),p([b()],Te.prototype,"data",2),p([b()],Te.prototype,"error",2),Te=p([C("erpl-sync-status")],Te);var ae=class extends _{constructor(){super();this.route={name:"discover"};this.sidebar=new pe({name:"width.sidebar",initial:220,min:160,max:()=>Math.min(400,(this.clientWidth||window.innerWidth)-600)});new xe(this,[this.sidebar]),this.addEventListener(cr,e=>{e.stopPropagation();let{route:t}=e.detail;this.leaves(t)?this.ask({proceed:()=>this.go(t)}):this.router?.navigate(t)}),this.addEventListener(be,e=>this.name(e.detail.title))}unsaved(){return!!this.renderRoot?.querySelector("erpl-curate")?.dirty}leaves(e){return!(e.name==="curate"&&this.route.name==="curate"&&e.id===this.route.id)&&this.unsaved()}confirmLeave(){return this.unsaved()?new Promise(e=>this.ask({proceed:()=>e(!0),keep:()=>e(!1)})):Promise.resolve(!0)}ask(e){if(this.question?.keep?.(),!this.question){let t=document.activeElement;for(;t?.shadowRoot?.activeElement;)t=t.shadowRoot.activeElement;this.returnFocus=t}this.question=e}answer(e){let t=this.question;this.question=void 0,e?t?.proceed():t?.keep?.()}go(e){this.route=e,this.router?.navigate(e)}name(e){document.title=e?`${e} · erpl-adt catalog`:"erpl-adt catalog"}show(e){this.route=e,e.name==="sync"?this.name("Sync status"):e.name==="feed"?this.name("Export"):e.name==="discover"&&this.name(e.domain??"")}connectedCallback(){super.connectedCallback(),this.router=new Tt,this.route=this.router.route,this.router.guard((e,t)=>this.leaves(e)?(this.ask({proceed:t}),!0):!1),this.router.subscribe(e=>this.show(e)),this.show(this.route)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}updated(){this.style.setProperty("--sidebar-width",`${this.sidebar.size}px`);let e=this.renderRoot.querySelector("dialog");e&&!e.open?(e.showModal(),e.querySelector(".keep").focus()):!e&&this.returnFocus&&(this.returnFocus.isConnected&&this.returnFocus.focus(),this.returnFocus=void 0)}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <erpl-splitter label="Resize navigation sidebar" .panel=${this.sidebar} .now=${this.sidebar.size}
        .limit=${this.sidebar.max}></erpl-splitter>
      <main class=${e?"flush":""}>${this.view(this.route)}</main>
      ${this.question?this.renderQuestion():d}`}renderQuestion(){return a`<dialog role="alertdialog" aria-labelledby="ask-title"
      @cancel=${e=>(e.preventDefault(),this.answer(!1))}>
      <strong id="ask-title">Discard unsaved changes?</strong>
      <p>Your edits to this entry are not saved.</p>
      <footer>
        <button type="button" class="keep" @click=${()=>this.answer(!1)}>Keep editing</button>
        <button type="button" @click=${()=>this.answer(!0)}>Discard changes</button>
      </footer>
    </dialog>`}view(e){switch(e.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${e.name==="entity"?e.id:""}
          domain=${e.name==="discover"&&e.domain||d}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${e.id} lens=${e.lens??"used-by"}
          view=${e.view??""} field=${e.field??""}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${e.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export entity-id=${e.entity??""}></erpl-feed-export>`}}};ae.styles=[S,T`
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
    `],p([ar({context:E}),y({attribute:!1})],ae.prototype,"transport",2),p([b()],ae.prototype,"route",2),p([b()],ae.prototype,"question",2),ae=p([C("erpl-app-shell")],ae);var q=class extends Error{constructor(e,t,i){super(t);this.kind=e;this.name="CatalogError";this.code=i}};function Ii(r){let{code:n,message:e}=r??{};return new q("rpc",typeof e=="string"?e:"Unknown MCP error",typeof n=="number"?n:void 0)}function Mi(r){if(r instanceof q)return r;let n=r instanceof Error?r.message:String(r);return new q("transport",n)}var Ko=r=>Object.fromEntries(Object.entries(r).filter(([,n])=>n!==void 0));function Wo(r){let n=Array.isArray(r.content)?r.content[0]:void 0,e=D(n)&&typeof n.text=="string"?n.text:"The tool failed";try{let t=JSON.parse(e),i=D(t)&&D(t.error)?t.error:t;if(D(i)&&typeof i.message=="string")return new q("tool",i.message)}catch{}return new q("tool",e)}function Go(r){if(!D(r))throw new q("protocol","Empty response from the MCP server");if(r.isError===!0)throw Wo(r);if(D(r.structuredContent))return r.structuredContent;let n=Array.isArray(r.content)?r.content[0]:void 0;if(D(n)&&typeof n.text=="string"){try{let e=JSON.parse(n.text);if(D(e))return e}catch{}throw new q("protocol","The tool returned no JSON object")}throw new q("protocol","The tool returned no content")}var Wt=class{constructor(){this.revision=0;this.invalidated=new Set}onInvalidate(n){return this.invalidated.add(n),()=>this.invalidated.delete(n)}invalidate(){this.revision+=1;for(let n of[...this.invalidated])n()}async toolArguments(n){let e=await this.rpc?.("tools/list",{}),t=w(D(e)?e.tools:void 0).find(i=>i.name===n);return Object.keys(k(k(t?.inputSchema)?.properties)??{})}async callTool(n,e={}){return Go(await this.toolsCall(n,Ko(e)))}async search(n,e={}){return Qn(await this.callTool("catalog_search",{query:n,mode:e.mode,max_results:e.maxResults,cursor:e.cursor,domain:e.domain,object_type:e.objectType,subtype:e.objectSubtype,curated_only:e.curatedOnly}))}async getEntity(n){try{return jt(await this.callTool("catalog_get",{id:n,sections:["all"]}))}catch(e){if(e instanceof q&&e.message.startsWith("No entity with id"))return null;throw e}}async edgesTo(n,e={}){let t={id:n,direction:"in",max_results:e.maxResults,cursor:e.cursor};return xr(await this.callTool("catalog_edges",t))}async edgesFrom(n,e={}){return xr(await this.callTool("catalog_edges",{id:n,kinds:e.kinds?.length?e.kinds:void 0,max_results:e.maxResults,cursor:e.cursor}))}async lineage(n,e={}){let t={id:n,max_depth:e.maxDepth,direction:e.direction},i=await this.callTool("catalog_lineage",t),s=$r(i);for(;i.has_more===!0;)i=await this.callTool("catalog_lineage",{...t,cursor:i.next_cursor}),s.chain.push(...$r(i).chain);return s}async lineageDiagram(n,e={}){let{direction:t,maxDepth:i,variant:s}=e,o={id:n,direction:t,max_depth:i,variant:s,include_svg:!0};return si(await this.callTool("catalog_lineage_diagram",o))}async lineageEdge(n,e){return ai(await this.callTool("catalog_lineage_edge",{from_id:n,to_id:e}))}async fieldLineageDiagram(n,e,t={}){let{direction:i,maxDepth:s,variant:o}=t,l={id:n,field:e,direction:i,max_depth:s,variant:o};return li(await this.callTool("catalog_field_lineage_diagram",l))}async driverTree(n){return Zn(await this.callTool("catalog_driver_tree",{id:n}))}async syncStatus(n={}){let e={max_results:n.maxResults};return ei(await this.callTool("catalog_sync_status",e))}async stats(){let n=ti(await this.callTool("catalog_stats")),e=this.syncedAt!==void 0&&n.cacheSyncedAt!==this.syncedAt;return this.syncedAt=n.cacheSyncedAt,e&&this.invalidate(),n}async objectTypes(n){let e={query:n||void 0};return ni(await this.callTool("catalog_object_types",e))}async objectSubtypes(n){let e={query:n||void 0};return ii(await this.callTool("catalog_object_subtypes",e))}async annotate(n,e){let{definition:t,owner:i,lob:s,confidentiality:o}=e;await this.callTool("catalog_annotate",{id:n,definition:t,owner:i,lob:s,confidentiality:o}),this.invalidate()}};var Li="erpl-adt.token",Gt=class{constructor(n=window){this.page=n;this.memory="";this.takeFromAddress()}get(){this.takeFromAddress();try{return this.page.sessionStorage.getItem(Li)??this.memory}catch{return this.memory}}ask(n){let e=this.get();return e&&e!==n?Promise.resolve(e):(this.asking??=this.prompt(n!=="").finally(()=>{this.asking=void 0}),this.asking)}keep(n){this.memory=n;try{this.page.sessionStorage.setItem(Li,n)}catch{}}takeFromAddress(){let{pathname:n,search:e,hash:t}=this.page.location,i=t.replace(/^#/,"").split("&"),s=i.find(c=>c.startsWith("token="));if(s===void 0)return;let o=i.filter(c=>!c.startsWith("token=")).join("&");this.page.history.replaceState(this.page.history.state,"",`${n}${e}${o?`#${o}`:""}`);let l=s.slice(6);try{l=decodeURIComponent(l)}catch{}l&&this.keep(l)}prompt(n){let e=this.page.document,t=e.createElement("dialog");t.setAttribute("data-erpl-token",""),t.setAttribute("aria-label","Access token");let i=e.createElement("form"),s=e.createElement("p");s.textContent=n?"That access token was not accepted. Enter the one the server was started with.":"This catalog needs an access token. Enter the one the server was started with.";let o=e.createElement("input");o.type="password",o.required=!0,o.autocomplete="off",o.setAttribute("aria-label","Access token");let l=e.createElement("button");return l.type="submit",l.textContent="Open catalog",i.append(s,o,l),t.append(i),e.body.append(t),new Promise(c=>{let h=!1,v=g=>{h||(h=!0,t.remove(),g&&this.keep(g),c(g))};i.addEventListener("submit",g=>{g.preventDefault();let f=o.value.trim();f&&v(f)}),t.addEventListener("cancel",()=>v(null)),t.addEventListener("close",()=>v(null)),typeof t.showModal=="function"?t.showModal():t.setAttribute("open",""),o.focus()})}};var Yo=3e5,Qo=9e4,Yt=class extends Wt{constructor(e={}){super();this.nextId=1;this.url=`${(e.baseUrl??"").replace(/\/+$/,"")}/mcp`,this.fetch=e.fetch??((t,i)=>fetch(t,i)),this.timeoutMs=e.timeoutMs??3e4,this.tokens=e.tokens??(!e.baseUrl&&!e.fetch&&typeof window<"u"?new Gt:void 0)}async post(e,t,i,s){try{let o=await this.fetch(this.url,{method:"POST",headers:{"Content-Type":"application/json",...s?{Authorization:`Bearer ${s}`}:{}},body:JSON.stringify({jsonrpc:"2.0",id:this.nextId++,method:e,params:t}),signal:AbortSignal.timeout(i)});return{response:o,body:await o.text()}}catch(o){throw Mi(o)}}toolsCall(e,t){let i=e==="catalog_export"?Yo:e==="adt_data_preview"?Qo:0,s=Math.max(this.timeoutMs,i);return this.send("tools/call",{name:e,arguments:t},s)}rpc(e,t){return this.send(e,t,this.timeoutMs)}async send(e,t,i){let s=this.tokens?.get()??"",{response:o,body:l}=await this.post(e,t,i,s);for(;o.status===401&&this.tokens;){let h=await this.tokens.ask(s);if(h===null)break;s=h,{response:o,body:l}=await this.post(e,t,i,s)}if(o.status===401&&this.tokens)throw new q("transport","The catalog server needs an access token");let c;try{c=JSON.parse(l)}catch{}if(c?.error)throw Ii(c.error);if(!o.ok)throw new q("transport",`The catalog server answered HTTP ${o.status}`);if(!c)throw new q("protocol","The catalog server did not answer with JSON");return c.result}};var ji=document.querySelector("erpl-app-shell");ji instanceof ae&&(ji.transport=new Yt);
