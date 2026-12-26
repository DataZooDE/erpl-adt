var Ln=Object.defineProperty;var jn=Object.getOwnPropertyDescriptor;var p=(r,i,e,t)=>{for(var n=t>1?void 0:t?jn(i,e):i,s=r.length-1,o;s>=0;s--)(o=r[s])&&(n=(t?o(i,e,n):o(n))||n);return t&&n&&Ln(i,e,n),n};var ht=globalThis,gt=ht.ShadowRoot&&(ht.ShadyCSS===void 0||ht.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,Qt=Symbol(),Er=new WeakMap,et=class{constructor(i,e,t){if(this._$cssResult$=!0,t!==Qt)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=i,this.t=e}get styleSheet(){let i=this.o,e=this.t;if(gt&&i===void 0){let t=e!==void 0&&e.length===1;t&&(i=Er.get(e)),i===void 0&&((this.o=i=new CSSStyleSheet).replaceSync(this.cssText),t&&Er.set(e,i))}return i}toString(){return this.cssText}},Or=r=>new et(typeof r=="string"?r:r+"",void 0,Qt),T=(r,...i)=>{let e=r.length===1?r[0]:i.reduce((t,n,s)=>t+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(n)+r[s+1],r[0]);return new et(e,r,Qt)},Nr=(r,i)=>{if(gt)r.adoptedStyleSheets=i.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of i){let t=document.createElement("style"),n=ht.litNonce;n!==void 0&&t.setAttribute("nonce",n),t.textContent=e.cssText,r.appendChild(t)}},Xt=gt?r=>r:r=>r instanceof CSSStyleSheet?(i=>{let e="";for(let t of i.cssRules)e+=t.cssText;return Or(e)})(r):r;var{is:Bn,defineProperty:Fn,getOwnPropertyDescriptor:zn,getOwnPropertyNames:qn,getOwnPropertySymbols:Un,getPrototypeOf:Vn}=Object,ft=globalThis,Mr=ft.trustedTypes,Hn=Mr?Mr.emptyScript:"",Jn=ft.reactiveElementPolyfillSupport,tt=(r,i)=>r,rt={toAttribute(r,i){switch(i){case Boolean:r=r?Hn:null;break;case Object:case Array:r=r==null?r:JSON.stringify(r)}return r},fromAttribute(r,i){let e=r;switch(i){case Boolean:e=r!==null;break;case Number:e=r===null?null:Number(r);break;case Object:case Array:try{e=JSON.parse(r)}catch{e=null}}return e}},bt=(r,i)=>!Bn(r,i),Pr={attribute:!0,type:String,converter:rt,reflect:!1,useDefault:!1,hasChanged:bt};Symbol.metadata??=Symbol("metadata"),ft.litPropertyMetadata??=new WeakMap;var le=class extends HTMLElement{static addInitializer(i){this._$Ei(),(this.l??=[]).push(i)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(i,e=Pr){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(i)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(i,e),!e.noAccessor){let t=Symbol(),n=this.getPropertyDescriptor(i,t,e);n!==void 0&&Fn(this.prototype,i,n)}}static getPropertyDescriptor(i,e,t){let{get:n,set:s}=zn(this.prototype,i)??{get(){return this[e]},set(o){this[e]=o}};return{get:n,set(o){let l=n?.call(this);s?.call(this,o),this.requestUpdate(i,l,t)},configurable:!0,enumerable:!0}}static getPropertyOptions(i){return this.elementProperties.get(i)??Pr}static _$Ei(){if(this.hasOwnProperty(tt("elementProperties")))return;let i=Vn(this);i.finalize(),i.l!==void 0&&(this.l=[...i.l]),this.elementProperties=new Map(i.elementProperties)}static finalize(){if(this.hasOwnProperty(tt("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(tt("properties"))){let e=this.properties,t=[...qn(e),...Un(e)];for(let n of t)this.createProperty(n,e[n])}let i=this[Symbol.metadata];if(i!==null){let e=litPropertyMetadata.get(i);if(e!==void 0)for(let[t,n]of e)this.elementProperties.set(t,n)}this._$Eh=new Map;for(let[e,t]of this.elementProperties){let n=this._$Eu(e,t);n!==void 0&&this._$Eh.set(n,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(i){let e=[];if(Array.isArray(i)){let t=new Set(i.flat(1/0).reverse());for(let n of t)e.unshift(Xt(n))}else i!==void 0&&e.push(Xt(i));return e}static _$Eu(i,e){let t=e.attribute;return t===!1?void 0:typeof t=="string"?t:typeof i=="string"?i.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(i=>this.enableUpdating=i),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(i=>i(this))}addController(i){(this._$EO??=new Set).add(i),this.renderRoot!==void 0&&this.isConnected&&i.hostConnected?.()}removeController(i){this._$EO?.delete(i)}_$E_(){let i=new Map,e=this.constructor.elementProperties;for(let t of e.keys())this.hasOwnProperty(t)&&(i.set(t,this[t]),delete this[t]);i.size>0&&(this._$Ep=i)}createRenderRoot(){let i=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return Nr(i,this.constructor.elementStyles),i}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(i=>i.hostConnected?.())}enableUpdating(i){}disconnectedCallback(){this._$EO?.forEach(i=>i.hostDisconnected?.())}attributeChangedCallback(i,e,t){this._$AK(i,t)}_$ET(i,e){let t=this.constructor.elementProperties.get(i),n=this.constructor._$Eu(i,t);if(n!==void 0&&t.reflect===!0){let s=(t.converter?.toAttribute!==void 0?t.converter:rt).toAttribute(e,t.type);this._$Em=i,s==null?this.removeAttribute(n):this.setAttribute(n,s),this._$Em=null}}_$AK(i,e){let t=this.constructor,n=t._$Eh.get(i);if(n!==void 0&&this._$Em!==n){let s=t.getPropertyOptions(n),o=typeof s.converter=="function"?{fromAttribute:s.converter}:s.converter?.fromAttribute!==void 0?s.converter:rt;this._$Em=n;let l=o.fromAttribute(e,s.type);this[n]=l??this._$Ej?.get(n)??l,this._$Em=null}}requestUpdate(i,e,t,n=!1,s){if(i!==void 0){let o=this.constructor;if(n===!1&&(s=this[i]),t??=o.getPropertyOptions(i),!((t.hasChanged??bt)(s,e)||t.useDefault&&t.reflect&&s===this._$Ej?.get(i)&&!this.hasAttribute(o._$Eu(i,t))))return;this.C(i,e,t)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(i,e,{useDefault:t,reflect:n,wrapped:s},o){t&&!(this._$Ej??=new Map).has(i)&&(this._$Ej.set(i,o??e??this[i]),s!==!0||o!==void 0)||(this._$AL.has(i)||(this.hasUpdated||t||(e=void 0),this._$AL.set(i,e)),n===!0&&this._$Em!==i&&(this._$Eq??=new Set).add(i))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let i=this.scheduleUpdate();return i!=null&&await i,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[n,s]of this._$Ep)this[n]=s;this._$Ep=void 0}let t=this.constructor.elementProperties;if(t.size>0)for(let[n,s]of t){let{wrapped:o}=s,l=this[n];o!==!0||this._$AL.has(n)||l===void 0||this.C(n,void 0,s,l)}}let i=!1,e=this._$AL;try{i=this.shouldUpdate(e),i?(this.willUpdate(e),this._$EO?.forEach(t=>t.hostUpdate?.()),this.update(e)):this._$EM()}catch(t){throw i=!1,this._$EM(),t}i&&this._$AE(e)}willUpdate(i){}_$AE(i){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(i)),this.updated(i)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(i){return!0}update(i){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(i){}firstUpdated(i){}};le.elementStyles=[],le.shadowRootOptions={mode:"open"},le[tt("elementProperties")]=new Map,le[tt("finalized")]=new Map,Jn?.({ReactiveElement:le}),(ft.reactiveElementVersions??=[]).push("2.1.2");var er=globalThis,Ir=r=>r,vt=er.trustedTypes,Dr=vt?vt.createPolicy("lit-html",{createHTML:r=>r}):void 0,tr="$lit$",de=`lit$${Math.random().toFixed(9).slice(2)}$`,rr="?"+de,Kn=`<${rr}>`,Se=document,nt=()=>Se.createComment(""),st=r=>r===null||typeof r!="object"&&typeof r!="function",ir=Array.isArray,qr=r=>ir(r)||typeof r?.[Symbol.iterator]=="function",Zt=`[ 	
\f\r]`,it=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,Lr=/-->/g,jr=/>/g,Te=RegExp(`>|${Zt}(?:([^\\s"'>=/]+)(${Zt}*=${Zt}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),Br=/'/g,Fr=/"/g,Ur=/^(?:script|style|textarea|title)$/i,nr=r=>(i,...e)=>({_$litType$:r,strings:i,values:e}),a=nr(1),at=nr(2),Zo=nr(3),V=Symbol.for("lit-noChange"),c=Symbol.for("lit-nothing"),zr=new WeakMap,Ce=Se.createTreeWalker(Se,129);function Vr(r,i){if(!ir(r)||!r.hasOwnProperty("raw"))throw Error("invalid template strings array");return Dr!==void 0?Dr.createHTML(i):i}var Hr=(r,i)=>{let e=r.length-1,t=[],n,s=i===2?"<svg>":i===3?"<math>":"",o=it;for(let l=0;l<e;l++){let d=r[l],h,b,g=-1,f=0;for(;f<d.length&&(o.lastIndex=f,b=o.exec(d),b!==null);)f=o.lastIndex,o===it?b[1]==="!--"?o=Lr:b[1]!==void 0?o=jr:b[2]!==void 0?(Ur.test(b[2])&&(n=RegExp("</"+b[2],"g")),o=Te):b[3]!==void 0&&(o=Te):o===Te?b[0]===">"?(o=n??it,g=-1):b[1]===void 0?g=-2:(g=o.lastIndex-b[2].length,h=b[1],o=b[3]===void 0?Te:b[3]==='"'?Fr:Br):o===Fr||o===Br?o=Te:o===Lr||o===jr?o=it:(o=Te,n=void 0);let w=o===Te&&r[l+1].startsWith("/>")?" ":"";s+=o===it?d+Kn:g>=0?(t.push(h),d.slice(0,g)+tr+d.slice(g)+de+w):d+de+(g===-2?l:w)}return[Vr(r,s+(r[e]||"<?>")+(i===2?"</svg>":i===3?"</math>":"")),t]},ot=class r{constructor({strings:i,_$litType$:e},t){let n;this.parts=[];let s=0,o=0,l=i.length-1,d=this.parts,[h,b]=Hr(i,e);if(this.el=r.createElement(h,t),Ce.currentNode=this.el.content,e===2||e===3){let g=this.el.content.firstChild;g.replaceWith(...g.childNodes)}for(;(n=Ce.nextNode())!==null&&d.length<l;){if(n.nodeType===1){if(n.hasAttributes())for(let g of n.getAttributeNames())if(g.endsWith(tr)){let f=b[o++],w=n.getAttribute(g).split(de),$=/([.?@])?(.*)/.exec(f);d.push({type:1,index:s,name:$[2],strings:w,ctor:$[1]==="."?xt:$[1]==="?"?wt:$[1]==="@"?$t:Re}),n.removeAttribute(g)}else g.startsWith(de)&&(d.push({type:6,index:s}),n.removeAttribute(g));if(Ur.test(n.tagName)){let g=n.textContent.split(de),f=g.length-1;if(f>0){n.textContent=vt?vt.emptyScript:"";for(let w=0;w<f;w++)n.append(g[w],nt()),Ce.nextNode(),d.push({type:2,index:++s});n.append(g[f],nt())}}}else if(n.nodeType===8)if(n.data===rr)d.push({type:2,index:s});else{let g=-1;for(;(g=n.data.indexOf(de,g+1))!==-1;)d.push({type:7,index:s}),g+=de.length-1}s++}}static createElement(i,e){let t=Se.createElement("template");return t.innerHTML=i,t}};function Ae(r,i,e=r,t){if(i===V)return i;let n=t!==void 0?e._$Co?.[t]:e._$Cl,s=st(i)?void 0:i._$litDirective$;return n?.constructor!==s&&(n?._$AO?.(!1),s===void 0?n=void 0:(n=new s(r),n._$AT(r,e,t)),t!==void 0?(e._$Co??=[])[t]=n:e._$Cl=n),n!==void 0&&(i=Ae(r,n._$AS(r,i.values),n,t)),i}var yt=class{constructor(i,e){this._$AV=[],this._$AN=void 0,this._$AD=i,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(i){let{el:{content:e},parts:t}=this._$AD,n=(i?.creationScope??Se).importNode(e,!0);Ce.currentNode=n;let s=Ce.nextNode(),o=0,l=0,d=t[0];for(;d!==void 0;){if(o===d.index){let h;d.type===2?h=new Fe(s,s.nextSibling,this,i):d.type===1?h=new d.ctor(s,d.name,d.strings,this,i):d.type===6&&(h=new kt(s,this,i)),this._$AV.push(h),d=t[++l]}o!==d?.index&&(s=Ce.nextNode(),o++)}return Ce.currentNode=Se,n}p(i){let e=0;for(let t of this._$AV)t!==void 0&&(t.strings!==void 0?(t._$AI(i,t,e),e+=t.strings.length-2):t._$AI(i[e])),e++}},Fe=class r{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(i,e,t,n){this.type=2,this._$AH=c,this._$AN=void 0,this._$AA=i,this._$AB=e,this._$AM=t,this.options=n,this._$Cv=n?.isConnected??!0}get parentNode(){let i=this._$AA.parentNode,e=this._$AM;return e!==void 0&&i?.nodeType===11&&(i=e.parentNode),i}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(i,e=this){i=Ae(this,i,e),st(i)?i===c||i==null||i===""?(this._$AH!==c&&this._$AR(),this._$AH=c):i!==this._$AH&&i!==V&&this._(i):i._$litType$!==void 0?this.$(i):i.nodeType!==void 0?this.T(i):qr(i)?this.k(i):this._(i)}O(i){return this._$AA.parentNode.insertBefore(i,this._$AB)}T(i){this._$AH!==i&&(this._$AR(),this._$AH=this.O(i))}_(i){this._$AH!==c&&st(this._$AH)?this._$AA.nextSibling.data=i:this.T(Se.createTextNode(i)),this._$AH=i}$(i){let{values:e,_$litType$:t}=i,n=typeof t=="number"?this._$AC(i):(t.el===void 0&&(t.el=ot.createElement(Vr(t.h,t.h[0]),this.options)),t);if(this._$AH?._$AD===n)this._$AH.p(e);else{let s=new yt(n,this),o=s.u(this.options);s.p(e),this.T(o),this._$AH=s}}_$AC(i){let e=zr.get(i.strings);return e===void 0&&zr.set(i.strings,e=new ot(i)),e}k(i){ir(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,t,n=0;for(let s of i)n===e.length?e.push(t=new r(this.O(nt()),this.O(nt()),this,this.options)):t=e[n],t._$AI(s),n++;n<e.length&&(this._$AR(t&&t._$AB.nextSibling,n),e.length=n)}_$AR(i=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);i!==this._$AB;){let t=Ir(i).nextSibling;Ir(i).remove(),i=t}}setConnected(i){this._$AM===void 0&&(this._$Cv=i,this._$AP?.(i))}},Re=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(i,e,t,n,s){this.type=1,this._$AH=c,this._$AN=void 0,this.element=i,this.name=e,this._$AM=n,this.options=s,t.length>2||t[0]!==""||t[1]!==""?(this._$AH=Array(t.length-1).fill(new String),this.strings=t):this._$AH=c}_$AI(i,e=this,t,n){let s=this.strings,o=!1;if(s===void 0)i=Ae(this,i,e,0),o=!st(i)||i!==this._$AH&&i!==V,o&&(this._$AH=i);else{let l=i,d,h;for(i=s[0],d=0;d<s.length-1;d++)h=Ae(this,l[t+d],e,d),h===V&&(h=this._$AH[d]),o||=!st(h)||h!==this._$AH[d],h===c?i=c:i!==c&&(i+=(h??"")+s[d+1]),this._$AH[d]=h}o&&!n&&this.j(i)}j(i){i===c?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,i??"")}},xt=class extends Re{constructor(){super(...arguments),this.type=3}j(i){this.element[this.name]=i===c?void 0:i}},wt=class extends Re{constructor(){super(...arguments),this.type=4}j(i){this.element.toggleAttribute(this.name,!!i&&i!==c)}},$t=class extends Re{constructor(i,e,t,n,s){super(i,e,t,n,s),this.type=5}_$AI(i,e=this){if((i=Ae(this,i,e,0)??c)===V)return;let t=this._$AH,n=i===c&&t!==c||i.capture!==t.capture||i.once!==t.once||i.passive!==t.passive,s=i!==c&&(t===c||n);n&&this.element.removeEventListener(this.name,this,t),s&&this.element.addEventListener(this.name,this,i),this._$AH=i}handleEvent(i){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,i):this._$AH.handleEvent(i)}},kt=class{constructor(i,e,t){this.element=i,this.type=6,this._$AN=void 0,this._$AM=e,this.options=t}get _$AU(){return this._$AM._$AU}_$AI(i){Ae(this,i)}},Jr={M:tr,P:de,A:rr,C:1,L:Hr,R:yt,D:qr,V:Ae,I:Fe,H:Re,N:wt,U:$t,B:xt,F:kt},Wn=er.litHtmlPolyfillSupport;Wn?.(ot,Fe),(er.litHtmlVersions??=[]).push("3.3.3");var Kr=(r,i,e)=>{let t=e?.renderBefore??i,n=t._$litPart$;if(n===void 0){let s=e?.renderBefore??null;t._$litPart$=n=new Fe(i.insertBefore(nt(),s),s,void 0,e??{})}return n._$AI(r),n};var sr=globalThis,_=class extends le{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let i=super.createRenderRoot();return this.renderOptions.renderBefore??=i.firstChild,i}update(i){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(i),this._$Do=Kr(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return V}};_._$litElement$=!0,_.finalized=!0,sr.litElementHydrateSupport?.({LitElement:_});var Gn=sr.litElementPolyfillSupport;Gn?.({LitElement:_});(sr.litElementVersions??=[]).push("4.2.2");var C=r=>(i,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(r,i)}):customElements.define(r,i)};var Yn={attribute:!0,type:String,converter:rt,reflect:!1,hasChanged:bt},Qn=(r=Yn,i,e)=>{let{kind:t,metadata:n}=e,s=globalThis.litPropertyMetadata.get(n);if(s===void 0&&globalThis.litPropertyMetadata.set(n,s=new Map),t==="setter"&&((r=Object.create(r)).wrapped=!0),s.set(e.name,r),t==="accessor"){let{name:o}=e;return{set(l){let d=i.get.call(this);i.set.call(this,l),this.requestUpdate(o,d,r,!0,l)},init(l){return l!==void 0&&this.C(o,void 0,r,l),l}}}if(t==="setter"){let{name:o}=e;return function(l){let d=this[o];i.call(this,l),this.requestUpdate(o,d,r,!0,l)}}throw Error("Unsupported decorator location: "+t)};function y(r){return(i,e)=>typeof e=="object"?Qn(r,i,e):((t,n,s)=>{let o=n.hasOwnProperty(s);return n.constructor.createProperty(s,t),o?Object.getOwnPropertyDescriptor(n,s):void 0})(r,i,e)}function v(r){return y({...r,state:!0,attribute:!1})}var Ee=(r,i,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof i!="object"&&Object.defineProperty(r,i,e),e);function Wr(r,i){return(e,t,n)=>{let s=o=>o.renderRoot?.querySelector(r)??null;if(i){let{get:o,set:l}=typeof t=="object"?e:n??(()=>{let d=Symbol();return{get(){return this[d]},set(h){this[d]=h}}})();return Ee(e,t,{get(){let d=o.call(this);return d===void 0&&(d=s(this),(d!==null||this.hasUpdated)&&l.call(this,d)),d}})}return Ee(e,t,{get(){return s(this)}})}}var S=T`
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
`;var Oe=class extends _{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};Oe.styles=[S,G,T`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],p([y()],Oe.prototype,"text",2),p([y({type:Boolean,reflect:!0,attribute:"on-sidebar"})],Oe.prototype,"onSidebar",2),Oe=p([C("erpl-section-label")],Oe);var he=class extends Event{constructor(i,e,t,n){super("context-request",{bubbles:!0,composed:!0}),this.context=i,this.contextTarget=e,this.callback=t,this.subscribe=n??!1}};var ze=class{constructor(i,e,t,n){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(s,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=s,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(s,o)),this.unsubscribe=o},this.host=i,e.context!==void 0){let s=e;this.context=s.context,this.callback=s.callback,this.subscribe=s.subscribe??!1}else this.context=e,this.callback=t,this.subscribe=n??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new he(this.context,this.host,this.t,this.subscribe))}};var _t=class{get value(){return this.o}set value(i){this.setValue(i)}setValue(i,e=!1){let t=e||!Object.is(i,this.o);this.o=i,t&&this.updateObservers()}constructor(i){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:t}]of this.subscriptions)e(this.o,t)},i!==void 0&&(this.value=i)}addCallback(i,e,t){if(!t)return void i(this.value);this.subscriptions.has(i)||this.subscriptions.set(i,{disposer:()=>{this.subscriptions.delete(i)},consumerHost:e});let{disposer:n}=this.subscriptions.get(i);i(this.value,n)}clearCallbacks(){this.subscriptions.clear()}};var or=class extends Event{constructor(i,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=i,this.contextTarget=e}},qe=class extends _t{constructor(i,e,t){super(e.context!==void 0?e.initialValue:t),this.onContextRequest=n=>{if(n.context!==this.context)return;let s=n.contextTarget??n.composedPath()[0];s!==this.host&&(n.stopPropagation(),this.addCallback(n.callback,s,n.subscribe))},this.onProviderRequest=n=>{if(n.context!==this.context||(n.contextTarget??n.composedPath()[0])===this.host)return;let s=new Set;for(let[o,{consumerHost:l}]of this.subscriptions)s.has(o)||(s.add(o),l.dispatchEvent(new he(this.context,l,o,!0)));n.stopPropagation()},this.host=i,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new or(this.context,this.host))}};function ar({context:r}){return(i,e)=>{let t=new WeakMap;if(typeof e=="object")return{get(){return i.get.call(this)},set(n){return t.get(this).setValue(n),i.set.call(this,n)},init(n){return t.set(this,new qe(this,{context:r,initialValue:n})),n}};{i.constructor.addInitializer((o=>{t.set(o,new qe(o,{context:r}))}));let n=Object.getOwnPropertyDescriptor(i,e),s;if(n===void 0){let o=new WeakMap;s={get(){return o.get(this)},set(l){t.get(this).setValue(l),o.set(this,l)},configurable:!0,enumerable:!0}}else{let o=n.set;s={...n,set(l){t.get(this).setValue(l),o?.call(this,l)}}}return void Object.defineProperty(i,e,s)}}}function O({context:r,subscribe:i}){return(e,t)=>{typeof t=="object"?t.addInitializer((function(){new ze(this,{context:r,callback:n=>{e.set.call(this,n)},subscribe:i})})):e.constructor.addInitializer((n=>{new ze(n,{context:r,callback:s=>{n[t]=s},subscribe:i})}))}}var ge=["used-by","depends-on","upstream","downstream","lineage","fields","drivers"],dr=["graph","table"],lr={name:"discover"};function Zn(r){let[i="",e=""]=r.split("?",2),t=new URLSearchParams(e),n;try{n=i.split("/").filter(Boolean).map(decodeURIComponent)}catch{return lr}let[s,o,l]=n;if(n.length===0){let d=t.get("domain");return d?{name:"discover",domain:d}:lr}if(s==="admin"&&n.length===2&&o==="sync")return{name:o};if(s==="admin"&&n.length===2&&o==="feed"){let d=t.get("entity");return d?{name:o,entity:d}:{name:o}}if(s==="curate"&&o&&n.length===2)return{name:"curate",id:o};if(s==="entity"&&o&&n.length===2)return{name:"entity",id:o};if(s==="entity"&&o&&n.length===3&&l==="relate"){let d=ge.find(g=>g===t.get("lens")),h=dr.find(g=>g===t.get("view")),b=t.get("field");return{name:"relate",id:o,...d&&{lens:d},...h&&{view:h},...b&&{field:b}}}return lr}function M(r){switch(r.name){case"discover":return r.domain?`/?${new URLSearchParams({domain:r.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(r.id)}`;case"relate":{let i=new URLSearchParams({...r.lens&&{lens:r.lens},...r.view&&{view:r.view},...r.field&&{field:r.field}}).toString();return`/entity/${encodeURIComponent(r.id)}/relate${i&&`?${i}`}`}case"curate":return`/curate/${encodeURIComponent(r.id)}`;case"sync":return"/admin/sync";case"feed":return r.entity?`/admin/feed?${new URLSearchParams({entity:r.entity})}`:"/admin/feed"}}var Gr=r=>{let i=r?.erpl;return typeof i=="number"?i:void 0},Tt=class{constructor(i=window){this.win=i;this.listeners=new Set;this.confirmed=!1;this.onPopState=i=>{let e=Gr(i.state);if(this.undoing){let{then:d}=this.undoing;this.undoing=void 0,d?.();return}let t=this.address(),n=e===void 0?0:e-this.at,s=this.confirmed;this.confirmed=!1;let o=()=>{this.confirmed=!0,this.win.history.go(n)};!s&&this.blocks?.(t,()=>{n?this.undoing?this.undoing.then=o:o():this.navigate(t)})?n?(this.undoing={},this.win.history.go(-n)):this.write("pushState",++this.at,M(this.current)):(this.at=e??this.at,this.show(t))};this.current=this.address();let e=Gr(i.history.state);this.at=e??0,e===void 0&&this.write("replaceState",this.at),i.addEventListener("popstate",this.onPopState)}guard(i){this.blocks=i}write(i,e,t){let n={...this.win.history.state,erpl:e};this.win.history[i](n,"",t)}get route(){return this.current}navigate(i,{replace:e=!1}={}){e||(this.at+=1),this.write(e?"replaceState":"pushState",this.at,M(i)),this.show(i)}subscribe(i){return this.listeners.add(i),()=>this.listeners.delete(i)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return Zn(this.win.location.pathname+this.win.location.search)}show(i){this.current=i;for(let e of this.listeners)e(i)}};var es=/^(\d{4}-\d\d-\d\d)[ T](\d\d:\d\d(?::\d\d(?:\.\d+)?)?)Z?$/;function Ne(r){let i=es.exec(r??"");if(!i)return null;let e=new Date(`${i[1]}T${i[2].slice(0,8)}Z`);return Number.isNaN(e.getTime())?null:e}var Ct=r=>String(r).padStart(2,"0");function ts(r){return new Intl.DateTimeFormat("en-GB",{timeZoneName:"short"}).formatToParts(r).find(e=>e.type==="timeZoneName")?.value??""}function lt(r){let i=Ne(r);return i?`${Ct(i.getHours())}:${Ct(i.getMinutes())} ${ts(i)}`:r??""}function ce(r){let i=Ne(r);return i?`${`${i.getFullYear()}-${Ct(i.getMonth()+1)}-${Ct(i.getDate())}`} ${lt(r)}`:r??""}function St(r,i){let e=n=>Date.UTC(n.getFullYear(),n.getMonth(),n.getDate()),t=Math.round((e(i)-e(r))/864e5);return t===0?"today":t===1?"yesterday":t>1&&t<=7?`${t} days ago`:new Date(e(r)).toISOString().slice(0,10)}function Yr(r){return["changed","added","removed","unchanged"].filter(e=>(r[e]??0)>0).map(e=>`${r[e]} ${e}`).join(" · ")||"No changes"}var rs={uses:"uses",uses_iobj:"uses",unit_of:"Unit",exception_ref:"Exception aggregation reference",hcpr_input:"Input",reference:"Reference characteristic",noncumulative_flow:"Non-cumulative flow",trfn_lookup:"Lookup",lineage:"Data flow",xref:"Cross-reference","elem-provider":"Query provider",fk:"Foreign key"};function Qr(r){let i=r.replace(/[_-]+/g," ");return rs[r]??i.charAt(0).toUpperCase()+i.slice(1)}var cr="erpl-navigate";function B(r,i){r.dispatchEvent(new CustomEvent(cr,{detail:{route:i},bubbles:!0,composed:!0}))}function I(r,i,e){i.button!==0||i.metaKey||i.ctrlKey||i.shiftKey||i.altKey||(i.preventDefault(),B(r,e))}var E=Symbol.for("erpl-adt-transport");var is=["ABAP","DDIC","CDS","BW"],ns=r=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${at`<path d=${r} />`}</svg>`,pr={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},te=class extends _{constructor(){super(...arguments);this.route={name:"discover"};this.failure="";this.request=0;this.onFocus=()=>void this.load()}connectedCallback(){super.connectedCallback(),window.addEventListener("focus",this.onFocus)}disconnectedCallback(){window.removeEventListener("focus",this.onFocus),super.disconnectedCallback()}updated(e){e.has("transport")&&(this.stats=void 0,this.types=void 0,this.failure=""),(e.has("transport")||e.has("route"))&&this.load()}async load(){let e=this.transport,t=++this.request;if(e)try{let[n,s]=await Promise.all([e.stats(),e.objectTypes()]);if(t!==this.request)return;this.stats=n,this.types=s,this.failure=""}catch(n){if(t!==this.request)return;this.failure=n instanceof Error?n.message:String(n)}}render(){let{route:e,stats:t}=this;return a`<div class="brand">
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
          ${is.map(n=>{let s=this.count(n);return this.link({name:"discover",domain:n},n,{current:e.name==="discover"&&e.domain===n,count:s,empty:s===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(t=>t.domain===e).reduce((t,n)=>t+n.count,0)}link(e,t,n){return a`<a
      href=${M(e)}
      class=${n.empty?"empty":""}
      aria-current=${n.current?"page":c}
      @click=${s=>I(this,s,e)}
    >
      ${n.icon?ns(n.icon):c}
      <span class="label">${t}</span>
      ${n.count===void 0?c:a`<span class="count">${n.count}</span>`}
      ${n.extra??c}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return c;let t=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${t} title=${t}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return c;let{systemSid:e,systemSids:t,schemaVersion:n,cacheSyncedAt:s}=this.stats,o=[e??(t.length>1?`${t.length} systems`:""),n?`schema v${n}`:"",s?`synced ${lt(s)}`:""].filter(Boolean);return o.length===0?c:a`<footer title=${s?ce(s):c}>${o.join(" · ")}</footer>`}};te.styles=[S,T`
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
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],te.prototype,"transport",2),p([y({attribute:!1})],te.prototype,"route",2),p([v()],te.prototype,"stats",2),p([v()],te.prototype,"types",2),p([v()],te.prototype,"failure",2),te=p([C("erpl-sidebar")],te);var dt="erpl-adt-ui.";function pt(r,i,e){return Math.round(Math.max(i,Math.min(r,e)))}function ct(r,i){try{return r(i??globalThis.localStorage)}catch{return}}function ss(r,i){let e=ct(t=>t.getItem(dt+r),i);return e&&/^[1-9]\d{0,4}$/.test(e)?Number(e):void 0}var os={ArrowLeft:"ArrowRight",ArrowRight:"ArrowLeft",ArrowDown:"ArrowUp"};function Xr(r,{shift:i,grows:e,size:t,min:n,max:s}){if(r==="Home")return n;if(r==="End")return pt(s,n,s);let o=i?50:10;if(r===e)return pt(t+o,n,s);if(r===os[e])return pt(t-o,n,s)}var pe=class{constructor(i){this.spec=i;this.listeners=new Set;this.wanted=ss(i.name),this.collapsed=ct(e=>e.getItem(`${dt}collapsed.${i.name}`))==="1"}subscribe(i){return this.listeners.add(i),()=>this.listeners.delete(i)}changed(){for(let i of this.listeners)i()}get min(){return this.spec.min}get max(){return Math.max(this.spec.min,Math.round(this.spec.max()))}get size(){let i=this.wanted??this.spec.initial;return i===void 0?void 0:pt(i,this.min,this.max)}set(i,e=!0){this.wanted=pt(i,this.min,this.max),e&&ct(t=>t.setItem(dt+this.spec.name,String(this.wanted))),this.changed()}reset(){this.wanted=void 0,ct(i=>i.removeItem(dt+this.spec.name)),this.collapse(!1)}collapse(i){this.collapsed=i;let e=`${dt}collapsed.${this.spec.name}`;ct(t=>i?t.setItem(e,"1"):t.removeItem(e)),this.changed()}};var Y=class extends _{constructor(){super(...arguments);this.label="";this.pane="before";this.collapsible="";this.dragging=!1}connectedCallback(){super.connectedCallback(),this.follow()}disconnectedCallback(){this.unsubscribe?.(),this.unsubscribe=void 0,super.disconnectedCallback()}willUpdate(e){e.has("panel")&&this.follow()}follow(){this.unsubscribe?.(),this.unsubscribe=this.panel?.subscribe(()=>this.requestUpdate())}get grows(){return this.pane==="above"?"ArrowDown":this.pane==="before"?"ArrowRight":"ArrowLeft"}current(){return this.panel?.size??this.now??this.panel?.min??0}at(e){return this.pane==="above"?e.clientY:e.clientX}down(e){if(e.button!==0||!this.panel)return;e.preventDefault(),e.currentTarget.setPointerCapture?.(e.pointerId);let n=this.panel.collapsed?this.panel.min:this.current();this.drag={pointer:e.pointerId,from:this.at(e),size:n,moved:!1},this.dragging=!0}move(e){let t=this.drag;if(!t||e.pointerId!==t.pointer||!this.panel)return;let n=this.at(e)-t.from;!n&&!t.moved||(t.moved=!0,this.panel.collapsed&&this.panel.collapse(!1),this.panel.set(t.size+(this.pane==="after"?-n:n),!1))}up(e){let t=this.drag;!t||e.pointerId!==t.pointer||(this.drag=void 0,this.dragging=!1,t.moved&&this.panel&&this.panel.set(this.current()))}key(e){let t=this.panel;if(!t||e.altKey||e.ctrlKey||e.metaKey)return;if(e.key==="Enter"){e.preventDefault(),t.reset();return}let n=Xr(e.key,{shift:e.shiftKey,grows:this.grows,size:this.current(),min:t.min,max:t.max});n!==void 0&&(e.preventDefault(),t.collapsed?t.collapse(!1):t.set(n))}renderToggle(e){if(!this.collapsible)return c;let t=`${e.collapsed?"Expand":"Collapse"} ${this.collapsible}`,n=this.pane==="before"!==e.collapsed;return a`<button type="button" aria-label=${t} title=${t} aria-expanded=${String(!e.collapsed)}
      @click=${()=>e.collapse(!e.collapsed)}>
      <svg viewBox="0 0 10 10" aria-hidden="true">${at`<path d=${n?"M6.5 1.5L3 5l3.5 3.5":"M3.5 1.5L7 5L3.5 8.5"} />`}</svg>
    </button>`}render(){let e=this.panel;if(!e)return c;this.toggleAttribute("data-collapsed",e.collapsed);let t=e.collapsed?0:this.current();return a`<div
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
    `],p([y({attribute:!1})],Y.prototype,"panel",2),p([y()],Y.prototype,"label",2),p([y({reflect:!0})],Y.prototype,"pane",2),p([y()],Y.prototype,"collapsible",2),p([y({attribute:!1})],Y.prototype,"now",2),p([y({attribute:!1})],Y.prototype,"limit",2),p([v()],Y.prototype,"dragging",2),Y=p([C("erpl-splitter")],Y);var ue={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},Ue=r=>(...i)=>({_$litDirective$:r,values:i}),fe=class{constructor(i){}get _$AU(){return this._$AM._$AU}_$AT(i,e,t){this._$Ct=i,this._$AM=e,this._$Ci=t}_$AS(i,e){return this.update(i,e)}update(i,e){return this.render(...e)}};var{I:as}=Jr,Zr=r=>r;var ti=r=>r.strings===void 0,ei=()=>document.createComment(""),Ve=(r,i,e)=>{let t=r._$AA.parentNode,n=i===void 0?r._$AB:i._$AA;if(e===void 0){let s=t.insertBefore(ei(),n),o=t.insertBefore(ei(),n);e=new as(s,o,r,r.options)}else{let s=e._$AB.nextSibling,o=e._$AM,l=o!==r;if(l){let d;e._$AQ?.(r),e._$AM=r,e._$AP!==void 0&&(d=r._$AU)!==o._$AU&&e._$AP(d)}if(s!==n||l){let d=e._$AA;for(;d!==s;){let h=Zr(d).nextSibling;Zr(t).insertBefore(d,n),d=h}}}return e},be=(r,i,e=r)=>(r._$AI(i,e),r),ls={},He=(r,i=ls)=>r._$AH=i,ri=r=>r._$AH,At=r=>{r._$AR(),r._$AA.remove()};var ur=Ue(class extends fe{constructor(r){if(super(r),r.type!==ue.PROPERTY&&r.type!==ue.ATTRIBUTE&&r.type!==ue.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!ti(r))throw Error("`live` bindings can only contain a single expression")}render(r){return r}update(r,[i]){if(i===V||i===c)return i;let e=r.element,t=r.name;if(r.type===ue.PROPERTY){if(i===e[t])return V}else if(r.type===ue.BOOLEAN_ATTRIBUTE){if(!!i===e.hasAttribute(t))return V}else if(r.type===ue.ATTRIBUTE&&e.getAttribute(t)===i+"")return V;return He(r),i}});var Rt="erpl-entity",ve="erpl-title";function Me(r,i,e){r.dispatchEvent(new CustomEvent(i,{detail:e,bubbles:!0,composed:!0}))}var ye=class extends _{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:c}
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
    `],p([y({reflect:!0})],Je.prototype,"kind",2),Je=p([C("erpl-pill")],Je);var Et=["Public","Internal","Confidential"],Ot=r=>Et.find(i=>i.toLowerCase()===r.toLowerCase())??r;var H=r=>r instanceof Error?r.message:String(r);var ds=["definition","owner","lob","confidentiality"],cs=r=>({definition:r.bizDefinition??"",owner:r.bizOwner??"",lob:r.bizLob??"",confidentiality:Ot(r.bizConfidentiality??"")}),Q=class extends _{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error="";this.saved=!1;this.onUnload=e=>{this.dirty&&e.preventDefault()}}get dirty(){return!this.saved&&!!this.entity&&Object.keys(this.changes()).length>0}connectedCallback(){super.connectedCallback(),window.addEventListener("beforeunload",this.onUnload)}disconnectedCallback(){window.removeEventListener("beforeunload",this.onUnload),super.disconnectedCallback()}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:t}=this;if(this.entity=void 0,this.saved=!1,this.saving=!1,this.error="",!e||!t)return;let n=()=>e===this.transport&&t===this.entityId;try{let s=await e.getEntity(t);if(!n())return;s&&(this.initial=this.draft=cs(s)),this.entity=s,s&&Me(this,ve,{title:s.technicalName})}catch(s){n()&&(this.error=H(s))}}changes(){let e={};for(let t of ds){let n=this.draft[t].trim();n!==this.initial[t].trim()&&(e[t]=n)}return e}back(){B(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:t,entityId:n}=this,s=this.changes();if(!(!t||this.saving||Object.keys(s).length===0)){this.saving=!0,this.error="";try{await t.annotate(n,s),n===this.entityId&&(this.saved=!0,this.back())}catch(o){n===this.entityId&&(this.error=`Save failed: ${H(o)}`)}finally{n===this.entityId&&(this.saving=!1)}}}edit(e){return t=>{this.draft={...this.draft,[e]:t.target.value}}}line(e,t){return a`<div>
      <label for=${e}>${t}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${ur(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,t=["",...Et,...e&&!Et.includes(e)?[e]:[]];return a`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit("confidentiality")}>
        ${t.map(n=>a`<option value=${n}>${n||"(unset)"}</option>`)}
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
        ${e?a`<erpl-pill kind="warning">Unsaved changes</erpl-pill>`:c}
        <span class="spacer"></span>
        <button type="button" ?disabled=${this.saving} @click=${this.back}>Cancel</button>
        <button type="submit" class="primary" ?disabled=${!e||this.saving}>Save</button>
      </div>
    </form>`}render(){let{entity:e}=this,t=e?[e.domain,e.objectType,e.technicalName].join(" · "):"";return a`
      ${e?a`<erpl-page-header entity title=${e.displayName||e.technicalName} subtitle=${t}>
            </erpl-page-header>
            ${this.renderForm()}`:c}
      ${e===null?a`<p class="muted">Entity not found</p>`:c}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${this.transport&&this.entityId&&e===void 0&&!this.error?a`<p class="meta">Loading…</p>`:c}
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
    `],p([y({attribute:"entity-id"})],Q.prototype,"entityId",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],Q.prototype,"transport",2),p([v()],Q.prototype,"entity",2),p([v()],Q.prototype,"initial",2),p([v()],Q.prototype,"draft",2),p([v()],Q.prototype,"saving",2),p([v()],Q.prototype,"error",2),Q=p([C("erpl-curate")],Q);var Nt=Ue(class extends fe{constructor(){super(...arguments),this.key=c}render(r,i){return this.key=r,i}update(r,[i,e]){return i!==this.key&&(He(r),this.key=i),e}});var ii=(r,i,e)=>{let t=new Map;for(let n=i;n<=e;n++)t.set(r[n],n);return t},ni=Ue(class extends fe{constructor(r){if(super(r),r.type!==ue.CHILD)throw Error("repeat() can only be used in text expressions")}dt(r,i,e){let t;e===void 0?e=i:i!==void 0&&(t=i);let n=[],s=[],o=0;for(let l of r)n[o]=t?t(l,o):o,s[o]=e(l,o),o++;return{values:s,keys:n}}render(r,i,e){return this.dt(r,i,e).values}update(r,[i,e,t]){let n=ri(r),{values:s,keys:o}=this.dt(i,e,t);if(!Array.isArray(n))return this.ut=o,s;let l=this.ut??=[],d=[],h,b,g=0,f=n.length-1,w=0,$=s.length-1;for(;g<=f&&w<=$;)if(n[g]===null)g++;else if(n[f]===null)f--;else if(l[g]===o[w])d[w]=be(n[g],s[w]),g++,w++;else if(l[f]===o[$])d[$]=be(n[f],s[$]),f--,$--;else if(l[g]===o[$])d[$]=be(n[g],s[$]),Ve(r,d[$+1],n[g]),g++,$--;else if(l[f]===o[w])d[w]=be(n[f],s[w]),Ve(r,n[g],n[f]),f--,w++;else if(h===void 0&&(h=ii(o,w,$),b=ii(l,g,f)),h.has(l[g]))if(h.has(l[f])){let N=b.get(o[w]),ee=N!==void 0?n[N]:null;if(ee===null){let me=Ve(r,n[g]);be(me,s[w]),d[w]=me}else d[w]=be(ee,s[w]),Ve(r,n[g],ee),n[N]=null;w++}else At(n[f]),f--;else At(n[g]),g++;for(;w<=$;){let N=Ve(r,d[$+1]);be(N,s[w]),d[w++]=N}for(;g<=f;){let N=n[g++];N!==null&&At(N)}return this.ut=o,He(r,d),V}});var re=class extends _{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let t=new Set(this.open);t.delete(e)||t.add(e),this.open=t}cells(e,t=""){return e.map((n,s)=>a`<div class="cell ${t}" style="flex-grow:${this.columns?.[s]??1}">${n}</div>`)}renderRow(e,t,n){let s=e.detail!==void 0&&e.detail!==null,o=s&&this.open.has(t),l=s?()=>this.toggle(t):e.onClick,d=h=>{h.target!==h.currentTarget||h.key!=="Enter"&&h.key!==" "||(h.preventDefault(),l?.())};return a`<div class="item">
      <div
        class="line row"
        role=${l?"button":c}
        tabindex=${l?"0":c}
        aria-expanded=${s?String(o):c}
        @click=${l??c}
        @keydown=${l?d:c}
      >
        ${n?a`<span class="chevron" aria-hidden="true">${s?o?"▾":"▸":""}</span>`:c}
        ${this.cells(e.cells)}
      </div>
      ${o?a`<div class="detail">${e.detail}</div>`:c}
    </div>`}render(){let e=this.rows.some(t=>t.detail!==void 0&&t.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${e?a`<span class="chevron"></span>`:c}
            ${this.cells(this.header.map(t=>t.toUpperCase()),"caps")}
          </div>`:c}
      ${ni(this.rows,(t,n)=>t.id??`#${n}`,(t,n)=>this.renderRow(t,t.id??`#${n}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:c}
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
    `],p([y({attribute:!1})],re.prototype,"header",2),p([y({attribute:!1})],re.prototype,"rows",2),p([y({attribute:!1})],re.prototype,"columns",2),p([y({attribute:"empty-text"})],re.prototype,"emptyText",2),p([v()],re.prototype,"open",2),re=p([C("erpl-divided-table")],re);var Ke=class extends _{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(e=>a`<dt class="muted">${e.label}</dt><dd class="${e.mono?"mono":""} ${e.multiline?"multiline":""}">${e.value??""}</dd>`)}
    </dl>`}};Ke.styles=[S,T`
      dl { display: grid; grid-template-columns: var(--kv-key-width, minmax(0, min(160px, 40%))) minmax(0, 1fr);
        margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: break-word; hyphens: auto; }
      dd.mono, dd .mono { overflow-wrap: anywhere; hyphens: manual; }
      .multiline { white-space: pre-wrap; }
    `],p([y({attribute:!1})],Ke.prototype,"entries",2),Ke=p([C("erpl-kv-table")],Ke);var Pe=r=>r.filter(i=>i.value!==null&&i.value!==void 0&&i.value!=="");function Mt(r,i){return r===null?null:r?i?`Yes (${i})`:"Yes":"No"}function mr(r){return r.constant!==null?`constant '${r.constant}'`:r.source??(r.isNull?"null":"")}function si(r){let i=Array.from({length:Math.max(r.leftFields.length,r.rightFields.length)},(t,n)=>`${r.leftFields[n]??"?"} = ${r.rightFields[n]??"?"}`).join(", "),e=Object.entries(r.properties).map(([t,n])=>`${t} ${n}`);return[i,...e].filter(Boolean).join(" · ")}function We(r,i){return r?i?a`${r} (${i})`:r:null}function oi(r,i){return[r.formula,r.constant!==null?`constant '${r.constant}'`:null,r.lookupObject!==null?a`${["lookup",r.lookupType].filter(Boolean).join(" ")} ${i(r.lookupObject)}`:null,[r.routineClass,r.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((t,n)=>a`${n?" · ":""}${t}`)}function ai(r){return[r.kind,[r.className,r.method].filter(Boolean).join("=>"),r.field].filter(Boolean).join(" · ")}function li(r,{block:i,name:e}){let t=Pe([{label:"Type",value:r.type},{label:"Source",value:We(e(r.sourceName),r.sourceType),mono:!0},{label:"Source system",value:r.sourceSystem,mono:!0},{label:"Target",value:We(e(r.targetName),r.targetType),mono:!0},{label:"Update mode",value:r.updateMode},{label:"Semantic group",value:r.semanticGroup.join(", "),mono:!0},{label:"Filter routine",value:r.filterRoutine,mono:!0},...r.settings.map(([s,o])=>({label:s,value:o,mono:!0})),{label:"Program flow",value:r.flow.join(" → ")}]),n=r.filters.map((s,o)=>({id:`filter-${o}`,cells:[a`<span class="mono">${s.field}</span>`,a`<span class="mono">${s.condition}</span>`,s.selected?"Yes":""],detail:s.routine?a`<pre class="mono" style="margin:0;overflow-x:auto">${s.routine}</pre>`:void 0}));return[i("dtp","Data transfer process",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`),n.length?i("dtp-filters","Filters",a`<erpl-divided-table
          .header=${["Field","Selection","Selected"]}
          .columns=${[2,4,1]}
          .rows=${n}
        ></erpl-divided-table>`):c]}function di(r,{block:i}){let e=Pe([{label:"Source system",value:r.sourceSystem,mono:!0},{label:"Type",value:r.type},{label:"Delta process",value:r.deltaProcess,mono:!0},{label:"Application component",value:r.applicationComponent,mono:!0},{label:"Adapter",value:r.adapter,mono:!0},...r.delta.map(([s,o])=>({label:s,value:o,mono:!0}))]),t=r.segments.map(s=>({id:s.id,cells:[a`<span class="mono">${s.id}</span>`,s.description,[s.psaVersion&&`PSA version ${s.psaVersion}`,(s.dateFrom||s.dateTo)&&`valid ${s.dateFrom??""} – ${s.dateTo??""}`,s.language&&`language ${s.language}`].filter(Boolean).join(" · ")]})),n=r.fields.map(s=>({id:s.name,cells:[a`<span class="mono">${s.name}</span>`,s.dataType,a`<span class="mono">${s.conversion}</span>`,s.transfer===null?"":s.transfer?"Yes":"No"]}));return[i("rsds","DataSource",a`<erpl-kv-table .entries=${e}></erpl-kv-table>`),t.length?i("segments","Segments",a`<erpl-divided-table
          .header=${["Segment","Description","Technical"]}
          .columns=${[1,2,4]}
          .rows=${t}
        ></erpl-divided-table>`):c,n.length?i("rsds-fields","Transfer and conversion",a`<erpl-divided-table
          .header=${["Field","Type","Conversion","Transfer"]}
          .columns=${[3,1,1,1]}
          .rows=${n}
        ></erpl-divided-table>`):c]}var ps={rows:"Rows",columns:"Columns",free:"Free"},us={CharacteristicValue:"characteristic value",HierarchyNodes:"hierarchy nodes",Hierarchy:"hierarchy",Formula:"formula",Text:"text",SingleValue:"single value",SeveralSingleValues:"several single values",Interval:"interval",SelectionOption:"selection option",Optional:"optional",Mandatory:"mandatory",MandatoryWithInitial:"mandatory, initial allowed",UserEntry:"manual entry",SAPExit:"SAP exit",CustomerExit:"customer exit",ReplacementPath:"replacement path",Authorization:"authorization"},ci=(...r)=>r.filter(Boolean).map(i=>us[i]??i).join(" · "),ms={good:"--success-dot",critical:"--warning-dot",bad:"--danger"},hs=({rank:r,severity:i,range:e})=>a`<div>
  <span aria-hidden="true" style="display:inline-block;width:8px;height:8px;margin-right:6px;border-radius:50%;
    background:var(${ms[i??""]??"--ink-subtle"})"></span>Level ${r??"?"}${i?` (${i})`:""}: ${e}</div>`,Ie=r=>a`<span class="mono">${r}</span>`,gs=(r,{name:i})=>({id:r.name,cells:[a`<div class="mono">${r.name}</div>${r.description?a`<div class="meta">${r.description}</div>`:c}`,Ie(i(r.infoObject)),ci(r.type,r.represents),ci(r.inputType,r.processing),Ie(r.defaults.join(", "))]});function pi(r,i){let{block:e,name:t}=i,n=(s,o,l,d,h)=>h.length?e(s,o,a`<erpl-divided-table
          .header=${l}
          .columns=${d}
          .rows=${h}
        ></erpl-divided-table>`):c;return[e("query","Query",a`<erpl-kv-table
      .entries=${r.infoProvider?[{label:"Provider",value:t(r.infoProvider),mono:!0}]:[]}
    ></erpl-kv-table>`),n("axes","Rows, columns, free characteristics",["Axis","Characteristic","Description"],[1,3,4],r.characteristics.map(s=>({id:`${s.axis}/${s.name}`,cells:[ps[s.axis],Ie(s.structure?s.name:t(s.name)),s.title]}))),n("filters","Filters and default values",["Characteristic","Selection","Kind"],[2,5,1],r.filters.map((s,o)=>({id:`${o}/${s.name}`,cells:[Ie(t(s.name)),Ie(s.condition),s.kind]}))),n("variables","Variables",["Variable","InfoObject","Type","Entry","Default"],[6,5,5,5,3],r.variables.map(s=>gs(s,i))),n("keyfigures","Key figures",["Key figure","Kind","Definition"],[6,3,10],r.keyFigures.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.name,s.kind,Ie(s.exception&&!s.definition?.includes("[exception")?`${s.definition??""} [exception: ${s.exception}]`:s.definition)]}))),n("conditions","Conditions",["Condition","Rule"],[3,5],r.conditions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.active?s.name:`${s.name} (inactive)`,Ie(s.rules.join("; "))]}))),n("exceptions","Exceptions",["Exception","Key figure","Alert levels"],[3,3,5],r.exceptions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.active?s.name:`${s.name} (inactive)`,s.keyFigures.join(", "),s.levels.map(hs)]})))]}var P=r=>typeof r=="object"&&r!==null&&!Array.isArray(r),k=r=>P(r)?r:null,x=r=>Array.isArray(r)?r.filter(P):[],m=r=>typeof r=="string"?r:null;function u(r){return typeof r=="string"?r===""?null:r:typeof r=="number"||typeof r=="boolean"?String(r):null}var L=r=>Array.isArray(r)?r.map(u).filter(i=>i!==null):[],A=r=>typeof r=="number"?Math.trunc(r):null,R=r=>typeof r=="boolean"?r:null,fs=new Set(["aq","id","sap","psa","dtp","ods","odp","sid","abap","hana","bw","ncum","url"]);function X(r){let e=r.replace(/([a-z0-9])([A-Z])/g,"$1 $2").split(/[\s_]+/).filter(Boolean).map(t=>fs.has(t.toLowerCase())?t.toUpperCase():t.toLowerCase()).join(" ");return e.charAt(0).toUpperCase()+e.slice(1)}var Pt=r=>r==="true"?"Yes":r==="false"?"No":r;var ui="bw_run_query",bs=1e3,vs=/^(U?(TINY|SMALL|BIG|HUGE)?INT(EGER)?|FLOAT|DOUBLE|DECIMAL.*)$/;function ys(r){return{columns:x(r.columns).map(i=>({name:u(i.name)??"",id:u(i.id)??"",numeric:vs.test(u(i.type)??"")})),rows:Array.isArray(r.rows)?r.rows.filter(Array.isArray):[],truncated:R(r.truncated)??!1}}var mi=r=>r.inputType?.startsWith("Mandatory")??!1,J=class extends _{constructor(){super(...arguments);this.query="";this.variables=[];this.typed=new Map;this.running=!1;this.failure="";this.request=0}willUpdate(e){e.has("query")&&(this.request++,this.typed=new Map,this.running=!1,this.failure="",this.result=void 0),e.has("transport")&&this.ask()}async ask(){this.live=void 0;let e=this.transport,t=[];try{t=await e?.toolArguments?.(ui)??[]}catch{}e===this.transport&&(this.live=t.length>0)}get inputs(){return this.variables.filter(e=>e.readyForInput)}value(e){return this.typed.get(e.name)??e.input}async run(e){if(e.preventDefault(),!this.transport||this.running)return;let t=this.inputs.flatMap(s=>this.value(s).split(";").map(o=>o.trim()).filter(Boolean).map(o=>`${s.name}=${o}`)),n=++this.request;this.running=!0,this.failure="",this.result=void 0;try{let s=await this.transport.callTool(ui,{query:this.query,variables:t.length?t:void 0,max_rows:bs});n===this.request&&(this.result=ys(s))}catch(s){n===this.request&&(this.failure=s instanceof Error?s.message:String(s))}n===this.request&&(this.running=!1)}field(e){return a`<label>
      <span><span class="mono">${e.name}</span>${mi(e)?a` <abbr title="mandatory">*</abbr>`:c}
        ${e.description?a`<span class="meta">${e.description}</span>`:c}</span>
      <input
        name=${e.name}
        ?required=${mi(e)&&e.inputType!=="MandatoryWithInitial"}
        placeholder=${e.represents==="Interval"?"low..high":""}
        .value=${this.value(e)}
        @input=${t=>{this.typed=new Map(this.typed).set(e.name,t.target.value)}}
      />
    </label>`}table(e){if(!e.rows.length)return a`<p class="muted" role="status">The query returned no data.</p>`;let t=A(e.rows.length)??0;return a`<p class="meta" role="status">
        ${e.truncated?`Showing the first ${t} rows.`:`${t} ${t===1?"row":"rows"}.`}
      </p>
      <div class="scroll">
        <table>
          <thead><tr>${e.columns.map(n=>a`<th class=${n.numeric?"numeric":""} title=${n.id||c}>${n.name}</th>`)}</tr></thead>
          <tbody>${e.rows.map(n=>a`<tr>${e.columns.map((s,o)=>a`<td class=${s.numeric?"numeric":""}>${n[o]??""}</td>`)}</tr>`)}</tbody>
        </table>
      </div>`}body(){return this.live===void 0?c:this.live?a`<form @submit=${e=>void this.run(e)}>
        ${this.inputs.map(e=>this.field(e))}
        ${this.inputs.length?a`<span class="meta">Values in SAP's internal format (date YYYYMMDD); several with “;”.</span>`:c}
        <button type="submit" ?disabled=${this.running}>${this.running?"Running…":"Run"}</button>
      </form>
      ${this.failure?a`<p role="alert">${this.failure}</p>`:c}
      ${this.result?this.table(this.result):c}`:a`<p class="muted">Not connected to SAP. Start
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
    `],p([y()],J.prototype,"query",2),p([y({attribute:!1})],J.prototype,"variables",2),p([y({attribute:!1})],J.prototype,"transport",2),p([v()],J.prototype,"live",2),p([v()],J.prototype,"typed",2),p([v()],J.prototype,"running",2),p([v()],J.prototype,"failure",2),p([v()],J.prototype,"result",2),J=p([C("erpl-bw-run-query")],J);var xs=new Set(["hcpr_input","lineage","field_mapping","xref","elem-provider"]);function hi(r){return xs.has(r.kind)||r.kind==="uses"&&r.fromObjectType!=="FUGR/FF"}function It(r,i,e){let t=r==="depends-on";return[...i.filter(n=>hi(n)!==t).map(n=>({edge:n,side:"to"})),...e.filter(n=>hi(n)===t).map(n=>({edge:n,side:"from"}))]}async function Ge(r){let i=await r(),e=[...i.edges];for(;i.nextCursor!==null;)i=await r(i.nextCursor),e.push(...i.edges);return e}var Dt=()=>({refs:new Map,inputs:new Map}),gi=500,ws=new Set(["lineage","xref","elem-provider"]);async function fi(r,i){let e=Dt(),{id:t,bw:n}=i,s=n&&(n.query||n.trfn||n.dtp);if(!n||!(n.infoObject||n.hcpr||s||n.providerFields.length))return e;let o=async()=>{let d=await Ge(h=>r.edgesFrom(t,{maxResults:gi,cursor:h}));for(let h of d)h.resolution==="resolved"&&h.toTechnicalName&&e.refs.set(h.toTechnicalName,h.toId)},l=async()=>{let d=await Ge(h=>r.edgesTo(t,{maxResults:gi,cursor:h}));for(let h of d)h.fromTechnicalName&&(h.kind==="hcpr_input"?e.inputs.set(h.fromTechnicalName,h.fromId):s&&ws.has(h.kind)&&e.refs.set(h.fromTechnicalName,h.fromId))};return await Promise.allSettled([o(),n.hcpr||s?l():Promise.resolve()]),e}var $s=200,ks=200;function _s(r){let[i="",e]=r.split("@"),t=i.split(".").join(" › ");return e?`Attribute ${e} of ${t}`:`Element ${t}`}var Ts={NAV:"navigation",DIS:"display"},ie=class extends _{constructor(){super(...arguments);this.references=Dt();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:t}=this;if(this.references=Dt(),!e||!t)return;let n=await fi(t,e);e===this.entity&&t===this.transport&&(this.references=n)}name(e,t=this.references.refs){if(!e)return e;let n=t.get(e);if(!n)return e;let s={name:"entity",id:n};return a`<a href=${M(s)} @click=${o=>I(this,o,s)}>${e}</a>`}block(e,t,n){return a`<section data-block=${e}>
      <erpl-section-label .text=${t}></erpl-section-label>
      ${n}
    </section>`}unread(e){if(e.schemaComplete)return c;let t=Math.max(e.unknownPartsTotal,e.unknownParts.length),n=t?`${t} ${t===1?"part":"parts"} not read`:"Some parts not read",s=t-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${n} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul>${e.unknownParts.map(o=>a`<li>${_s(o)} <span class="mono meta">${o}</span></li>`)}</ul>
            ${s>0?a`<p class="meta">… and ${s} more</p>`:c}`:c}
    </div>`}missing(e){let t=this.entity?.objectType,n=t==="TRFN"||t==="DTPA";return e.detailsUnavailable===null&&!(n&&!e.trfn&&!e.dtp)?c:this.block("unavailable","Definition",a`<p class="muted" role="note">
      ${e.detailsUnavailable===null?"No definition of this object was read, so its fields and rules are not shown.":`Details not available from this system: ${e.detailsUnavailable}`}
    </p>`)}infoObject(e){let t=e.stockCoverage,n=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),s=(h,b)=>({label:h,value:b&&this.name(b),mono:!0}),o=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:s("Reference characteristic",e.exceptionRefIobj),l=Pe([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},o,s("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},s("Inflow",e.inflowIobj),s("Outflow",e.outflowIobj),s("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:t?.periods},{label:"Stock coverage calculation",value:t?.calculationType},s("Stock key figure",t?.stockKeyfigure??null),s("Demand key figure",t?.demandKeyfigure??null),{label:"Time granularity",value:t?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((h,b)=>a`${b?", ":""}${this.name(h)}`):null,mono:!0},{label:"Master data",value:Mt(e.hasMasterData)},{label:"Texts",value:Mt(e.hasTexts,n)},{label:"Hierarchies",value:Mt(e.hasHierarchies,e.hierarchyTimeDependency)}]),d=e.attributes.map(h=>({id:h.name,cells:[a`<span class="mono">${this.name(h.name)}</span>`,[h.type&&(Ts[h.type]??h.type),h.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${h.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${l}></erpl-kv-table>`)}
      ${d.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${d}
          ></erpl-divided-table>`):c}
    `}nodes(e){let t=[...e.nodes];for(let{node:n}of e.inputs)t.some(s=>s.name===n)||t.push({name:n,type:null,isDefault:!1,joins:[]});return t.map(n=>{let s=e.inputs.filter(o=>o.node===n.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(e.mappings.filter(l=>l.node===n.name&&l.input===o.input).length)]}));return this.block(`node-${n.name}`,`${n.type??"node"} ${n.name}`,a`
        ${n.joins.map(o=>a`<p class="join mono">Join: ${si(o)}</p>`)}
        ${s.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${s}
            ></erpl-divided-table>`:c}
      `)})}mappings(e){if(!e.mappings.length)return c;let t=this.filter.trim().toLowerCase(),n=t?e.mappings.filter(d=>[d.target,mr(d),d.input,d.node].some(h=>h.toLowerCase().includes(t))):e.mappings,s=new Set(e.mappings.map(d=>d.node)).size>1,o=n.slice(0,$s).map(d=>({id:`${d.node}/${d.input}/${d.target}`,cells:[a`<span class="mono">${this.name(d.target)}</span>`,a`<span class="mono">← ${mr(d)}</span>`,a`<span class="mono muted">${d.input}</span>`,...s?[a`<span class="mono muted">${d.node}</span>`]:[]]})),l=n.length-o.length;return this.block("mappings","Mappings",a`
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
    `)}transformation(e){let t=Pe([{label:"Source",value:We(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:We(this.name(e.targetName),e.targetType),mono:!0}]),n=e.rules.map((o,l)=>({id:`rule-${l}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${oi(o,d=>this.name(d))}</span>`]})),s=e.routines.map((o,l)=>({id:`routine-${l}`,cells:[a`<span class="mono">${ai(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`)}
      ${n.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${n}
          ></erpl-divided-table>`):c}
      ${s.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${s}></erpl-divided-table>`):c}
    `}providerFields(e){if(!e.providerFields.length||this.viewed(e))return c;let t=e.providerFields.slice(0,ks).map((s,o)=>({id:`field-${o}`,cells:[a`<span class="mono">${s.name}</span>`,a`<span class="mono">${this.name(s.infoObject)}</span>`,a`<span class="mono">${s.dimension}</span>`,[s.role?.replaceAll("_"," "),s.aggregation].filter(Boolean).join(" · ")]})),n=e.providerFields.length-t.length;return this.block("fields","Provider fields",a`
      <erpl-divided-table .header=${["Field","InfoObject","Dimension","Role"]} .columns=${[2,2,2,2]}
        .rows=${t}></erpl-divided-table>
      ${n>0?a`<p class="meta">${n} more — <span class="mono">erpl-adt catalog get</span> shows all.</p>`:c}
    `)}viewed(e){return!!(e.infoObject||e.adso||e.hcpr||e.trfn||e.query||e.dtp||e.rsds)}other(e){if(this.viewed(e))return c;let t=Object.keys(e.raw).filter(n=>n!=="schema_complete"&&n!=="details_unavailable"&&!n.startsWith("unknown_parts")&&!(n==="provider_fields"&&e.providerFields.length));return t.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${t.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):c}render(){let e=this.entity?.bw;if(!e)return c;let t=e.adso?Pe([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[],n={block:(s,o,l)=>this.block(s,o,l),name:s=>this.name(s)};return a`
      ${this.missing(e)}
      ${this.unread(e)}
      ${e.query&&this.entity?.objectType==="ELEM"?a`<erpl-bw-run-query
            query=${this.entity.technicalName}
            .variables=${e.query.variables}
            .transport=${this.transport}
          ></erpl-bw-run-query>`:c}
      ${e.query?pi(e.query,n):c}
      ${e.dtp?li(e.dtp,n):c}
      ${e.rsds?di(e.rsds,n):c}
      ${e.infoObject?this.infoObject(e.infoObject):c}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`):c}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:c}
      ${e.trfn?this.transformation(e.trfn):c}
      ${this.providerFields(e)}
      ${this.other(e)}
    `}};ie.styles=[S,T`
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
    `],p([y({attribute:!1})],ie.prototype,"entity",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],ie.prototype,"transport",2),p([v()],ie.prototype,"references",2),p([v()],ie.prototype,"filter",2),p([v()],ie.prototype,"showUnread",2),ie=p([C("erpl-bw-section")],ie);function hr(r){let i=r.objectType.split("/")[0];return i==="ADSO"?"adso":i==="IOBJ"?["KYF","UNI"].includes(r.objectSubtype??"")?null:"infoobject":i==="RSDS"?"datasource":i==="TABL"||i==="DDLS"||i==="VIEW"?"table":null}function bi(r){let i=x(r.columns).map(e=>({name:m(e.name)??"",description:m(e.description),key:R(e.key)??!1}));return{table:m(r.table)??"",what:m(r.what)??"",system:m(r.system),columns:i,rows:(Array.isArray(r.rows)?r.rows:[]).filter(Array.isArray).map(e=>e.map(t=>P(t)?JSON.stringify(t):String(t??""))),totalRows:A(r.total_rows),limitReached:R(r.limit_reached)??!1,notes:L(r.notes)}}var vi="adt_data_preview",Cs=[10,100,500,1e3],Ss={adso:[["","Active data"],["inbound","Inbound data"],["changelog","Change log"]],infoobject:[["","Attributes"],["time-dependent","Time-dependent"],["texts","Texts"]]},K=class extends _{constructor(){super(...arguments);this.loading=!1;this.failure="";this.rowCount=100;this.selected="";this.request=0}willUpdate(e){!(e.has("entity")&&e.get("entity")?.id!==this.entity?.id)&&!e.has("transport")||(this.request+=1,this.data=void 0,this.failure="",this.loading=!1,this.selected="",this.check())}async check(){this.available=void 0;let e=this.transport,t=[];try{t=await e?.toolArguments?.(vi)??[]}catch{}e===this.transport&&(this.available=t.length>0)}async load(){let e=this.entity,t=e&&hr(e);if(!e||!t||!this.transport)return;let n=++this.request;this.loading=!0,this.failure="";try{let s=await this.transport.callTool(vi,{object:e.technicalName,object_type:t,part:(t==="datasource"?e.bw?.rsds?.sourceSystem:this.selected)||void 0,rows:this.rowCount,format:"json"});if(n!==this.request)return;this.data=bi(s)}catch(s){if(n!==this.request)return;this.data=void 0,this.failure=H(s)}this.loading=!1}choose(e,t){t(e.target.value),(this.data||this.failure||this.loading)&&this.load()}renderBar(e){let t=Ss[e];return a`<div class="bar">
      ${t?a`<select aria-label="Which data" @change=${n=>this.choose(n,s=>this.selected=s)}>
            ${t.map(([n,s])=>a`<option value=${n} ?selected=${n===this.selected}>${s}</option>`)}
          </select>`:c}
      <select aria-label="Rows" @change=${n=>this.choose(n,s=>this.rowCount=Number(s))}>
        ${Cs.map(n=>a`<option value=${n} ?selected=${n===this.rowCount}>${n} rows</option>`)}
      </select>
      <button ?disabled=${this.loading} @click=${()=>void this.load()}>
        ${this.data||this.failure?"Refresh":"Load preview"}
      </button>
      ${this.loading?a`<span class="muted" role="status">Reading from SAP…</span>`:c}
    </div>`}renderData(e){let t=`${e.rows.length} ${e.rows.length===1?"row":"rows"}`;return a`<p class="meta">
        ${t} from <span class="mono">${e.table}</span> (${e.what})${e.limitReached?", the limit: there may be more":""}${e.system?` · live from ${e.system}`:""}
      </p>
      ${e.notes.map(n=>a`<p class="meta">${n}</p>`)}
      ${e.rows.length===0?a`<p class="muted">The table has no rows.</p>`:a`<div class="scroll" tabindex="0" aria-label="Preview rows">
            <table class="mono">
              <thead>
                <tr>${e.columns.map(n=>a`<th title=${n.description??""}>${n.name}</th>`)}</tr>
              </thead>
              <tbody>
                ${e.rows.map(n=>a`<tr>${n.map(s=>a`<td title=${s}>${s}</td>`)}</tr>`)}
              </tbody>
            </table>
          </div>`}`}render(){let e=this.entity&&hr(this.entity);return e?a`<section>
      <erpl-section-label text="Data preview"></erpl-section-label>
      ${this.available===void 0?c:this.available?a`${this.renderBar(e)}
              ${this.failure?a`<p role="alert">Could not read the data: ${this.failure}</p>`:c}
              ${this.data?this.renderData(this.data):c}`:a`<p class="muted">Data preview needs a live SAP connection. Start the server with
              <span class="mono">erpl-adt catalog webui &lt;catalog&gt; --live</span> and your connection
              flags or profile.</p>`}
    </section>`:c}};K.styles=[S,G,T`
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
    `],p([y({attribute:!1})],K.prototype,"entity",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],K.prototype,"transport",2),p([v()],K.prototype,"available",2),p([v()],K.prototype,"loading",2),p([v()],K.prototype,"failure",2),p([v()],K.prototype,"data",2),p([v()],K.prototype,"rowCount",2),p([v()],K.prototype,"selected",2),K=p([C("erpl-data-preview")],K);var As=7;function xi(r,i){let e=Ne(r.extractedAt);return[r.domain,r.objectType,r.technicalName,e&&`extracted ${St(e,i)}`].filter(Boolean).join(" · ")}function wi(r,i){if(r.bw&&(!r.bw.schemaComplete||r.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(r.isCurated)return{kind:"success",label:"Curated"};let e=Ne(r.extractedAt),t=n=>Date.UTC(n.getFullYear(),n.getMonth(),n.getDate());return e&&(t(i)-t(e))/864e5>As?{kind:"neutral",label:"Stale"}:null}var $i=r=>r.filter(i=>!!i.value);function ki(r){return $i([{label:"Definition",value:r.bizDefinition,multiline:!0},{label:"Owner",value:r.bizOwner},{label:"Line of business",value:r.bizLob},{label:"Confidentiality",value:r.bizConfidentiality&&Ot(r.bizConfidentiality)},{label:"Curated by",value:r.bizCuratedBy},{label:"Curated at",value:ce(r.bizCuratedAt)}])}function _i(r){if(!r.dataType)return"";let i=r.notes?.precision,e=r.length??(typeof i=="number"?i:null);return e===null?r.dataType:`${r.dataType}(${r.decimals?`${e},${r.decimals}`:e})`}function Rs(r){return P(r)?[[r.low,r.high].filter(e=>e!==void 0&&e!=="").join(" – "),r.text].filter(Boolean).join(" "):String(r)}var Es=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function Os(r){return r.annotations?r.annotations.map(String):Object.entries(r.notes??{}).filter(([i,e])=>!Es.has(i)&&!(i==="info_object"&&e===r.name)).map(([i,e])=>`${i}: ${typeof e=="object"?JSON.stringify(e):e}`)}var yi=r=>r.length?a`${r.map(i=>a`<div>${i}</div>`)}`:null;function Ti(r){return $i([{label:"Check table",value:r.checkTable,mono:!0},{label:"Fixed values",value:yi((r.fixedValues??[]).map(Rs))},{label:"Aggregation",value:r.aggregation},{label:"Unit",value:r.unit,mono:!0},{label:"Exception aggregation",value:r.exceptionAggregation},{label:"Non-cumulative",value:r.nonCumulative?"Yes":null},{label:"Formula",value:r.formula,mono:!0},{label:"Source expression",value:r.sourceExpression,mono:!0},{label:"Annotations",value:yi(Os(r)),mono:!0}])}var Z=class extends _{constructor(){super(...arguments);this.entityId="";this.readOnly=!1;this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let t=this.renderRoot.querySelector(".more");t&&!e.composedPath().includes(t)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let t=await this.transport.getEntity(this.entityId);if(e!==this.request)return;this.entity=t,Me(this,Rt,{id:this.entityId,entity:t}),Me(this,ve,{title:t?t.technicalName:"Not found"})}catch(t){e===this.request&&(this.failure=t instanceof Error?t.message:String(t))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,t){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,B(this,t)}}>${e}</button>`}link(e,t,n=""){return a`<a class=${n} href=${M(e)}
      @click=${s=>I(this,s,e)}>${t}</a>`}renderHeader(e,t){let n=wi(e,t);return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}>
        ${n?a`<erpl-pill slot="pill" kind=${n.kind}>${n.label}</erpl-pill>`:c}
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
      <div class="subtitle mono">${xi(e,t)}</div>
    </header>`}renderContext(e){let t=ki(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${t.length?a`<erpl-kv-table .entries=${t}></erpl-kv-table>`:a`<p class="muted">Not curated yet${this.readOnly?c:a` · ${this.link({name:"curate",id:e.id},"Add business context")}`}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return c;if(e.bw?.query?.characteristics.length)return c;let t=e.fields.some(d=>d.role),n=e.fields.some(d=>d.dataType),s=e.fields.some(d=>d.description),o=(...d)=>d.filter(([h])=>h).map(([,h])=>h),l=e.fields.map(d=>{let h=Ti(d);return{id:d.name,cells:o([!0,a`<span class="mono">${d.name}</span>${d.isKey?a` <span class="meta">key</span>`:c}`],[t,d.role?.replace(/_/g," ")??""],[n,a`<span class="mono">${_i(d)}</span>`],[s,d.description??""]),detail:h.length?a`<erpl-kv-table .entries=${h}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${Nt(e.id,a`<erpl-divided-table
          .header=${o([!0,"Name"],[t,"Role"],[n,"Type"],[s,"Description"])}
          .columns=${o([!0,3],[t,2],[n,2],[s,4])} .rows=${l}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.entity;if(e===void 0)return a`<p class="note">Loading…</p>`;if(e===null)return a`<div class="note">
        <p>This entity is not in the catalog.</p>
        <p>It may not have been synced, or the link is from another catalog.</p>
        <slot name="missing"></slot>
      </div>`;let t=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(e,t)} ${this.renderContext(e)}
      ${e.bw?a`<erpl-bw-section .entity=${e} .transport=${this.transport}></erpl-bw-section>`:c}
      ${this.renderFields(e)}
      ${this.readOnly?c:a`<erpl-data-preview .entity=${e} .transport=${this.transport}></erpl-data-preview>`}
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
    `],p([y({attribute:"entity-id"})],Z.prototype,"entityId",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],Z.prototype,"transport",2),p([y({attribute:"read-only",type:Boolean})],Z.prototype,"readOnly",2),p([y({attribute:!1})],Z.prototype,"now",2),p([v()],Z.prototype,"entity",2),p([v()],Z.prototype,"failure",2),p([v()],Z.prototype,"menuOpen",2),Z=p([C("erpl-entity-page")],Z);var De=new Set(["ELEM","IOBJ"]),fr=[{code:"ADSO",meaning:"DataStore object (advanced): a BW table that stores data."},{code:"HCPR",meaning:"CompositeProvider: a view that unions or joins other providers."},{code:"MPRO",meaning:"MultiProvider: the older form of a CompositeProvider."},{code:"CUBE",meaning:"InfoCube: an older, star-schema data store."},{code:"IOBJ",meaning:"InfoObject: a characteristic or key figure that fields are built from."},{code:"IOBJ CHA",meaning:"Characteristic: what data is broken down by, e.g. customer."},{code:"IOBJ KYF",meaning:"Key figure: what is measured, e.g. revenue."},{code:"ELEM",meaning:"Query element: a query or one of its reusable parts."},{code:"REP",meaning:"Query (report) on a provider."},{code:"RKF",meaning:"Restricted key figure: a key figure limited to some values."},{code:"CKF",meaning:"Calculated key figure: a key figure computed by a formula."},{code:"RSDS",meaning:"DataSource: data as it arrives from a source system."},{code:"TRFN",meaning:"Transformation: the field mapping and rules of a load."},{code:"DTPA",meaning:"Data transfer process: the job that moves data from a source to a target."}];function Ye(r,i){return r==="ELEM"&&i?i:r==="IOBJ"&&i?`IOBJ ${i}`:r}var Ns={ELEM:"Query elements"},Ci={ELEM:{REP:"Queries",CKF:"Calculated key figures",RKF:"Restricted key figures",STR:"Structures",VAR:"Variables",FILT:"Filters",SOB:"Selection objects"}},Si=r=>Ns[r]??r;function Ai(r,i,e){let t=Object.keys(Ci[r]??{}),n=s=>t.includes(s)?t.indexOf(s):t.length;return n(i)-n(e)||i.localeCompare(e)}var Ri=(r,i)=>Ci[r]?.[i]??null,Ei=r=>fr.find(i=>i.code===r)?.meaning??"";function br(r){let i=r.replace(/^(DTP|TR)_/,"");return i.length>=24&&/^[0-9A-Z]+$/.test(i)&&/\d/.test(i)}function ne(r,i){let e=!!i&&i!==r;return e&&br(r)?{title:i,detail:r,mono:!1}:{title:r,detail:e?i:"",mono:!0}}var Ms=500,gr=new WeakMap;function Oi(r,i){let e=gr.get(r);if(!e){gr.set(r,e=new Map);let n=r.onInvalidate?.(()=>(gr.delete(r),n?.()))}let t=e.get(i);return t||(t=(async()=>{let n=new Map,s;do{let o=await r.search("",{objectType:i,maxResults:Ms,cursor:s});for(let{entity:l}of o.hits)l.objectSubtype&&n.set(l.id,l.objectSubtype);s=o.hasMore?o.nextCursor??void 0:void 0}while(s!==void 0);return n})().catch(()=>(e.delete(i),new Map)),e.set(i,t)),t}var xe=class{constructor(i,e){this.host=i;this.panels=e;this.stop=[];i.addController(this)}hostConnected(){let i=()=>this.host.requestUpdate();if(window.addEventListener("resize",i),this.stop=[...this.panels.map(e=>e.subscribe(i)),()=>window.removeEventListener("resize",i)],typeof ResizeObserver<"u"){let e=new ResizeObserver(i);e.observe(this.host),this.stop.push(()=>e.disconnect())}}hostDisconnected(){for(let i of this.stop)i();this.stop=[]}};var Mi="http://www.w3.org/2000/svg",Ni="http://www.w3.org/1999/xlink",Ps=new Set(["svg","g","defs","desc","title","rect","circle","ellipse","line","polyline","polygon","path","text","tspan","marker","linearGradient","radialGradient","stop","clipPath","pattern","mask"]),Pi=r=>new Set(r.split(" ")),Is=Pi("id class role x y x1 y1 x2 y2 dx dy cx cy r rx ry width height viewbox preserveaspectratio d points transform fill fill-opacity fill-rule stroke stroke-width stroke-opacity stroke-dasharray stroke-dashoffset stroke-linecap stroke-linejoin stroke-miterlimit paint-order opacity color visibility display pointer-events font-family font-size font-weight font-style letter-spacing text-anchor dominant-baseline alignment-baseline marker-start marker-mid marker-end markerwidth markerheight markerunits refx refy orient offset stop-color stop-opacity gradientunits gradienttransform patternunits patterncontentunits patterntransform clip-path clip-rule clippathunits mask maskunits maskcontentunits vector-effect style href"),Ds=Pi("fill fill-opacity stroke stroke-width stroke-opacity stroke-dasharray stroke-linecap stroke-linejoin opacity color font-family font-size font-weight font-style letter-spacing text-anchor dominant-baseline pointer-events stop-color stop-opacity"),Ls=r=>!r.includes("\\")&&!/image-set|image\s*\(|cross-fade|url\s*\((?!\s*["']?\s*#)/i.test(r),js=r=>r.split(";").filter(i=>Ds.has(i.split(":")[0].trim().toLowerCase())).join(";").trim();function Bs(r){let i=r.localName.toLowerCase(),e=r.value;return r.name==="xmlns"||/^(xmlns|xml):/.test(r.name)||!Is.has(i)&&!/^(data|aria)-/.test(i)||!Ls(e)?null:i==="href"?e.trim().startsWith("#")?e:null:i==="style"?js(e)||null:e}function Ii(r){let i=document.createElementNS(Mi,r.localName);for(let e of r.attributes){let t=Bs(e);t!==null&&(e.namespaceURI===Ni?i.setAttributeNS(Ni,e.name,t):e.name.includes(":")||i.setAttribute(e.name,t))}for(let e of r.childNodes)e.nodeType===Node.TEXT_NODE?i.append(e.textContent??""):e.nodeType===Node.ELEMENT_NODE&&Di(e)&&i.append(Ii(e));return i}var Di=r=>(r.namespaceURI===Mi||r.namespaceURI===null)&&Ps.has(r.localName);function Lt(r){let i=new DOMParser().parseFromString(r,"image/svg+xml"),e=i.documentElement;return!e||e.localName!=="svg"||!Di(e)||i.getElementsByTagName("parsererror").length?null:Ii(e)}var ji=r=>Object.entries(k(r)??{}).flatMap(([i,e])=>{let t=u(e);return t===null?[]:[[i,t]]});function Fs(r){let i=u(r.low),e=u(r.high),t=[i,e].filter(Boolean).join(" – "),n=[u(r.op),t].filter(Boolean).join(" ");return{field:u(r.field)??u(r.name)??"",condition:n&&`${R(r.excluding)?"not ":""}${n}`,selected:R(r.selected)??!1,routine:u(r.routine)}}function Bi(r){let i=k(r.dtp_settings);return i?{type:u(i.dtp_type),sourceName:u(i.source_name),sourceType:u(i.source_type),sourceSystem:u(i.source_system),targetName:u(i.target_name),targetType:u(i.target_type),updateMode:u(i.request_selection_mode),semanticGroup:L(i.semantic_groups),filterRoutine:u(i.filter_routine),settings:[i.extraction,i.execution,i.runtime,i.error_handling,i.dtp_execution,i.settings].flatMap(ji).map(([e,t])=>[X(e),Pt(t)]),flow:x(k(i.definition)?.program_flow).map(e=>u(e.name)??u(e.id)??"").filter(Boolean),filters:x(r.dtp_filters).sort((e,t)=>(A(e.ordinal)??0)-(A(t.ordinal)??0)).map(Fs)}:null}var zs={true:"Yes",false:"No"},qs={real_time:"Real-time delta",gen_delta_field:"Generic delta field",gen_delta_type:"Generic delta type",decimal_character:"Decimal character"},Us=new Map([["D","Transaction data"],["TRAN","Transaction data"],["ATTR","Master data attributes"],["TEXT","Texts"],["HIER","Hierarchies"]]),Vs=new Map([["ASCIICONV","Text file"]]),Li=(r,i)=>r&&i.has(r)?`${i.get(r)} (${r})`:r,Hs=r=>r.replace(/^#\/\/\/[^/]*\//,"");function Fi(r){let i=k(r.rsds_settings);if(!i)return null;let e=k(i.adapter),t=k(i.delta),n=x(e?.generic_property).map(s=>`${u(s.attribute)}=${u(s.value)??""}`);return{sourceSystem:u(i.source_system),type:Li(u(i.rsds_type),Us),deltaProcess:u(i.delta_process),applicationComponent:u(i.application_component),adapter:e&&([Li(u(e.name)??u(e.kind),Vs),...n].filter(Boolean).join(" · ")||null),delta:[t?.properties,t?.generic_delta,t?.conversion].flatMap(ji).filter(([s,o])=>!(s==="delta"&&o===i.delta_process)).map(([s,o])=>[qs[s]??X(s),zs[o]??Hs(o)]),segments:x(i.segments).map(s=>({id:u(s.id)??"",description:u(s.description),psaVersion:u(k(s.technical_segment_info)?.psa_version),dateFrom:u(s.date_from_field),dateTo:u(s.date_to_field),language:u(s.language_field)})),fields:x(r.rsds_fields).map(s=>({name:u(s.name)??"",dataType:u(s.data_type),conversion:u(s.conversion_routine),transfer:R(s.transfer)}))}}var zi=["rows","columns","free"],Ui={Equal:"=",NotEqual:"<>",GreaterThan:">",GreaterEqual:">=",LessThan:"<",LessEqual:"<=",TopN:"top",BottomN:"bottom",TopPercent:"top %",BottomPercent:"bottom %"},Qe=r=>u(k(r.description)?.value);function yr(r){return[...x(r.members),...x(r.child_members)].flatMap(i=>[i,...yr(i)])}function Js(r){let i=e=>{let t=u(k(r[`${e}_value`])?.value);if(t===null)return null;let n=u(r[`${e}_value_desc`]);return n&&n!==t?`${t} (${n})`:t};return[i("from"),i("to")].filter(Boolean).join(" – ")}function Vi(r){let i=u(r.operator)??"Equal",e=Js(r),t=i==="Between"?"":Ui[i]??i;return`${R(r.exclude)?"not ":""}${[t,e].filter(Boolean).join(" ")}`}function Ks(r){return x(k(r.default_values)?.selections).flatMap(e=>x(e.tokens).map(Vi))}function Ws(r){let i=x(k(r.default_values)?.selections),e=t=>{let n=k(t);return u(n?.type)==="Value"?u(n?.value):null};return i.flatMap(t=>x(t.tokens)).flatMap(t=>{if(R(t.exclude))return[];let n=u(t.operator)??"Equal",s=e(t.from_value);if(!s)return[];if(n==="Equal")return[s];let o=e(t.to_value);return n==="Between"&&o?[`${s}..${o}`]:[]}).join(";")}function Gs(r,i){let e=u(k(r.first_member)?.member),t=A(r.alert_level);return[e&&i.get(e),Vi(r),t===null?null:`(alert ${t})`].filter(Boolean).join(" ")}function Ys(r,i){return x(r.conditions).map((e,t)=>({name:Qe(e)??`Condition ${t+1}`,active:R(e.active)??!0,rules:x(e.tokens).map(n=>Gs(n,i))}))}var vr=["good","critical","bad"];function qi(r,i,e){let[t,n]=[i,e].map(s=>s==="#"?null:s);return r==="Between"?t&&n?`${t} to ${n}`:t?`from ${t}`:`up to ${n??""}`:`${Ui[r??"Equal"]??r} ${t??""}`.trim()}function Qs(r){let i=/^([a-z]+)([1-3])$/i.exec(u(r)??""),e=i?vr.indexOf(i[1].toLowerCase()):-1;if(i&&e>=0)return{rank:e*3+Number(i[2]),severity:vr[e]};let t=A(r);return{rank:t,severity:t===null?null:vr[Math.floor((t-1)/3)]??null}}function Xs(r,i,e){return Array.isArray(r.exceptions)?x(r.exceptions).map((t,n)=>({name:u(t.description)??`Exception ${n+1}`,active:R(t.active)??!0,keyFigures:x(t.key_figures).map(s=>u(s.name)??u(s.key_figure)??u(s.id)??""),levels:x(t.levels).map(s=>({rank:A(s.rank),severity:u(s.severity),range:qi(u(s.operator),u(s.low),u(s.high))}))})):x(i.exceptions).map((t,n)=>{let s=x(t.tokens),o=[k(t.defined_cell_first_struc),...s.map(l=>k(l.first_member))].map(l=>e.get(u(l?.member)??"")).filter(l=>!!l);return{name:Qe(t)??`Exception ${n+1}`,active:R(t.active)??!0,keyFigures:[...new Set(o)],levels:s.map(l=>({...Qs(l.alert_level),range:qi(u(l.operator),u(k(l.from_value)?.value),u(k(l.to_value)?.value))}))}})}function Hi(r){if(!Array.isArray(r.query_components))return null;let i=x(r.query_components).sort((f,w)=>(A(f.ordinal)??0)-(A(w.ordinal)??0)),e=k(i.find(f=>f.role==="component")?.definition)??{},t=k(e.main_component)??{},n=x(e.sub_components),s=f=>u(f.component_type)??"",o=new Map,l=new Map;for(let f of zi)for(let w of x(t[f])){let $=u(w.info_object_name);$&&o.set(`${f}/${$}`,w);for(let N of yr(w)){let ee=u(N.id),me=Qe(N);ee&&me&&l.set(ee,me)}}let d=zi.flatMap(f=>i.filter(w=>w.role===f).map(w=>{let $=u(w.name)??"",N=o.get(`${f}/${$}`),ee=N?.kind==="CustomDimension",me=N&&ee?yr(N).map(Qe).filter(Boolean).join(", "):"",Rr=N?Qe(N):null;return{axis:f,name:$,structure:ee,title:me?[Rr,me].filter(Boolean).join(": "):Rr}})),h=i.filter(f=>f.role==="filter"&&u(f.formula)!==null).map(f=>({name:u(f.name)??"",condition:u(f.formula),kind:k(f.attributes)?.usageType==="asFilter"?"Fixed":"Default"})),b=i.filter(f=>s(f)==="VARIABLE").map(f=>{let w=u(f.name)??"",$=n.find(N=>N.technical_name===w)??{};return{name:w,description:Qe($),infoObject:u($.info_object)??u(k(f.attributes)?.infoObject),type:u($.type),represents:u($.represents),inputType:u($.input_type),processing:u($.proc_type),defaults:Ks($),readyForInput:R($.ready_for_input)??!1,input:Ws($)}}),g=i.filter(f=>s(f)==="RESTRICTEDMEASURE"||s(f)==="CALCULATEDMEASURE"||(f.role==="member"||f.role==="definition")&&(s(f)==="selection"||s(f)==="formula")).map(f=>{let w=u(f.formula),$=s(f)==="RESTRICTEDMEASURE"||s(f)==="selection"&&(Array.isArray(f.restrictions)||!!w?.includes(" WHERE ")),N=u(f.exception_aggregation),ee=u(f.exception_ref_iobj);return{name:u(f.name)??"",kind:$?"restricted":s(f)==="selection"?"basic":"calculated",definition:w,exception:N&&[N,ee].filter(Boolean).join(" by ")}});return{infoProvider:u(e.info_provider),characteristics:d,filters:h,variables:b,keyFigures:g,conditions:Ys(t,l),exceptions:Xs(e,t,l)}}function Zs(r){return{periods:A(r.periods),calculationType:u(r.calculation_type),stockKeyfigure:u(r.stock_keyfigure),demandKeyfigure:u(r.demand_keyfigure),timeGranularity:u(r.time_granularity)}}function eo(r){let i=k(r.infoobject);if(!i)return null;let e=k(i.stock_coverage),t=u(i.iobj_type),n=u(i.inventory_type);return{iobjType:t,aggregation:u(i.aggregation),exceptionAggregation:u(i.exception_aggregation),exceptionRefIobj:u(i.exception_ref_iobj),unitIobj:u(i.unit_iobj),fixedUnit:u(i.fixed_unit),fixedCurrency:u(i.fixed_currency),decimals:A(i.decimals),inventoryType:n,inflowIobj:u(i.inflow_iobj),outflowIobj:u(i.outflow_iobj),valueChangeIobj:u(i.value_change_iobj),stockCoverage:e&&Zs(e),hasMasterData:R(i.has_master_data),hasTexts:R(i.has_texts),textsLanguageDependent:R(i.texts_language_dependent),textsTimeDependent:R(i.texts_time_dependent),hasHierarchies:R(i.has_hierarchies),hierarchyTimeDependency:u(k(i.hierarchy_props)?.time_dependency),compounding:L(x(r.iobj_compounding).map(s=>s.compound_iobj)),attributes:x(r.iobj_attributes).map(s=>({name:u(s.attribute_iobj)??"",type:u(s.attr_type),timeDependent:R(s.time_dependent),navName:u(s.nav_name)})),isKeyFigure:t==="KYF",isNonCumulative:n==="1"||n==="2"}}var Ji={activate_data:["Activate data","activateData"],write_changelog:["Write change log","writeChangelog"],unique_records:["Unique data records","uniqueDataRecords"],direct_update:["Direct update","directUpdate"],planning_mode:["Planning mode","planningMode"],is_ncum:["Non-cumulative key figures","isNcum"],snapshot:["Snapshot scenario","snapShotScenario"],cube_delta_only:["Cube delta only","cubeDeltaOnly"]};function to(r){let i=k(r.adso_settings);if(!i)return null;let e=new Set(["ncumtim",...Object.values(Ji).map(([,s])=>s)]),t=[];for(let[s,[o]]of Object.entries(Ji)){let l=R(i[s]);l!==null&&t.push({label:o,value:l?"Yes":"No"})}let n=u(i.ncum_time);n!==null&&t.push({label:"Non-cumulative time characteristic",value:n});for(let[s,o]of Object.entries(k(i.settings)??{})){let l=u(o);!e.has(s)&&l!==null&&t.push({label:X(s),value:Pt(l)})}return{modelType:u(i.model_type),rows:t}}function ro(r){let i={};for(let[e,t]of Object.entries(r)){let n=u(t);n!==null&&(i[e]=n)}return i.join_type===i.joinType&&delete i.join_type,{leftFields:L(r.left_fields),rightFields:L(r.right_fields),properties:i}}function io(r){return["hcpr_settings","hcpr_nodes","hcpr_inputs","hcpr_mappings"].some(e=>e in r)?{nodes:x(r.hcpr_nodes).map(e=>({name:u(e.node)??"",type:u(e.node_type),isDefault:R(e.is_default)??!1,joins:x(e.joins).map(ro)})),inputs:x(r.hcpr_inputs).map(e=>({node:u(e.node)??"",input:u(e.input)??"",alias:u(e.alias),provider:u(e.provider),providerType:u(e.provider_type)})),mappings:x(r.hcpr_mappings).map(e=>({node:u(e.node)??"",input:u(e.input)??"",target:u(e.target_field)??"",source:u(e.source_field),constant:typeof e.constant=="string"?e.constant:null,isNull:R(e.is_null)??!1}))}:null}function no(r){if(!["trfn_settings","trfn_rules","trfn_routines"].some(t=>t in r))return null;let e=k(r.trfn_settings);return{sourceName:u(e?.source_name),sourceType:u(e?.source_type),targetName:u(e?.target_name),targetType:u(e?.target_type),rules:x(r.trfn_rules).map(t=>({ruleId:u(t.rule_id),groupId:u(t.group_id),ruleType:u(t.rule_type),kind:u(t.kind),sourceFields:L(t.source_fields),targetFields:L(t.target_fields),formula:u(t.formula),constant:u(t.constant),lookupObject:u(t.lookup_object),lookupType:u(t.lookup_type),routineClass:u(t.routine_class),routineMethod:u(t.routine_method)})),routines:x(r.trfn_routines).map(t=>({kind:u(t.kind),className:u(t.class_name),method:u(t.method),field:u(t.field),source:u(t.abap_source)}))}}function so(r){let i=k(Array.isArray(r)?r[0]:r);return i?u(i.reason)??"the system does not serve it":null}function Ki(r){if(!P(r))return null;let i=L(r.unknown_parts);return{raw:r,infoObject:eo(r),adso:to(r),hcpr:io(r),trfn:no(r),query:Hi(r),dtp:Bi(r),rsds:Fi(r),providerFields:x(r.provider_fields).map(e=>({name:u(e.name)??"",infoObject:u(e.info_object),dimension:u(e.dimension),role:u(e.role),aggregation:u(e.aggregation)})),detailsUnavailable:so(r.details_unavailable),schemaComplete:R(r.schema_complete)??!0,unknownParts:i,unknownPartsTotal:A(r.unknown_parts_total)??i.length}}function oo(r){let i=k(r?.exception_aggregation),e=u(i?.type);if(!i||e===null)return null;let t=L(i.ref_characteristics),n=t.length?t.join(", "):u(i.ref_characteristic);return n===null?e:`${e} by ${n}`}function ao(r){let i=k(r.annotations);return{name:m(r.name)??"",dataType:m(r.data_type),role:m(r.role),description:m(r.description),length:A(r.length),decimals:A(r.decimals),aggregation:m(r.aggregation),unit:m(r.unit),formula:m(r.formula),isKey:R(r.is_key)??!1,checkTable:m(r.check_table),fixedValues:Array.isArray(r.fixed_values)?r.fixed_values:null,sourceExpression:m(r.source_expression),annotations:Array.isArray(r.annotations)?r.annotations:null,notes:i,exceptionAggregation:oo(i),nonCumulative:i?.non_cumulative===!0}}function jt(r){let i=m(r.biz_curated_by),e=m(r.biz_curated_at);return{id:m(r.id)??"",domain:m(r.domain)??"",objectType:m(r.object_type)??"",objectSubtype:m(r.object_subtype),technicalName:m(r.technical_name)??"",displayName:m(r.display_name)??"",packageOrInfoarea:m(r.package_or_infoarea),bizDefinition:m(r.biz_definition),bizOwner:m(r.biz_owner),bizLob:m(r.biz_lob),bizConfidentiality:m(r.biz_confidentiality),bizCuratedBy:i,bizCuratedAt:e,extractedAt:m(r.extracted_at),changedAt:m(r.changed_at),sourceTable:m(r.source_table),fields:x(r.fields).map(ao),bw:Ki(r.bw),isCurated:i!==null||e!==null}}function lo(r){let i=jt(r);return{...i,isCurated:i.isCurated||r.curated===!0}}function Wi(r){return{hits:x(r.hits).map(i=>({entity:lo(i),score:typeof i.score=="number"?i.score:0,similar:typeof i.curated=="boolean"&&typeof i.score=="number"&&i.score<=100})),hasMore:R(r.has_more)??!1,nextCursor:A(r.next_cursor)}}function Gi(r){return{id:m(r.id)??"",fromId:m(r.from_id)??"",toId:m(r.to_id)??"",kind:m(r.kind)??"",kinds:L(r.kinds).length?L(r.kinds):[m(r.kind)??""],fromSubtype:m(r.from_subtype)??m(r.from_object_subtype),toSubtype:m(r.to_subtype)??m(r.to_object_subtype),resolution:m(r.resolution)??"",detail:k(r.detail),depth:A(r.depth),fromTechnicalName:m(r.from_technical_name),fromObjectType:m(r.from_object_type),fromDisplayName:m(r.from_display_name),toTechnicalName:m(r.to_technical_name),toObjectType:m(r.to_object_type),toDisplayName:m(r.to_display_name)}}function xr(r){return{edges:x(r.edges).map(Gi),hasMore:R(r.has_more)??!1,nextCursor:A(r.next_cursor)}}function wr(r){return{chain:x(r.chain).map(Gi),truncated:R(r.truncated)??!1,truncatedBy:m(r.truncated_by)}}function Yi(r){return x(r.fields).map(i=>({name:m(i.name)??"",formula:m(i.formula)??""}))}function co(r){return{id:m(r.id)??"",startedAt:m(r.started_at)??"",finishedAt:m(r.finished_at)??"",mode:m(r.mode)??"",scope:m(r.scope)??"",added:A(r.added)??0,changed:A(r.changed)??0,removed:A(r.removed)??0,unchanged:A(r.unchanged)??0,status:m(r.status)??"",warnings:(Array.isArray(r.warnings)?r.warnings:[]).flatMap(po),warningCount:A(r.warning_count)??(Array.isArray(r.warnings)?r.warnings.length:0),incompleteScopes:L(r.incomplete_scopes)}}function po(r){if(typeof r=="string")return[{message:r,count:1}];let i=k(r),e=m(i?.message);return e===null?[]:[{message:e,count:A(i?.count)??1}]}function Qi(r){return x(r.runs).map(co)}function Xi(r){let i=k(r.cache_last_run);return{entityCount:A(r.entity_count)??0,fieldCount:A(r.field_count)??0,edgeCount:A(r.edge_count)??0,unresolvedEdgeCount:A(r.unresolved_edge_count)??0,curatedEntityCount:A(r.curated_entity_count)??0,schemaVersion:A(r.schema_version)??0,systemSid:m(r.system_sid),systemSids:Array.isArray(r.system_sids)?r.system_sids.map(String):[],cacheSyncedAt:m(r.cache_synced_at),cacheSyncedScope:m(r.cache_synced_scope),cacheLastRun:i&&{finishedAt:m(i.finished_at)??"",scope:m(i.scope)??"",status:m(i.status)??""}}}function Zi(r){return{domain:m(r.domain)??"",objectType:m(r.object_type)??"",count:A(r.count)??0}}function en(r){return x(r.types).map(Zi)}function tn(r){return x(r.subtypes).map(i=>({...Zi(i),objectSubtype:m(i.object_subtype)??""}))}function rn(r){return{svg:m(r.svg),renderer:m(r.renderer)??"none",reason:m(r.reason),nodes:x(r.nodes).map(i=>({id:m(i.id)??"",technicalName:m(i.technical_name)??"",objectType:m(i.object_type)??"",subtype:m(i.subtype)??"",displayName:m(i.display_name)??"",depth:A(i.depth)??0})),edges:x(r.edges).map(i=>({fromId:m(i.from_id)??"",toId:m(i.to_id)??"",kind:m(i.kind)??""})),truncated:R(r.truncated)??!1,omitted:{upstream:A(k(r.omitted)?.upstream)??0,downstream:A(k(r.omitted)?.downstream)??0}}}var Bt=r=>{let i=k(r)??{};return{id:m(i.id)??"",technicalName:m(i.technical_name)??"",objectType:m(i.object_type)??"",displayName:m(i.display_name)??""}},nn=r=>{let i=k(r);return i?{kind:m(i.kind)??"",className:m(i.class)??"",method:m(i.method)??"",code:m(i.code)}:null},uo=r=>P(r)?u(r.kind)??u(r.type):u(r);function mo(r){let i=u(r.op)??"",e=u(r.low)??"",t=u(r.high)??"",n=t?`${e} – ${t}`:e,s=u(r.routine),o=[r.excluding===!0?"not":"",i&&i!=="EQ"&&i!=="BT"?i:"",n].filter(Boolean).join(" ");return s?`${o?`${o}; `:""}routine ${s}`:o||"any value"}function sn(r){let i=k(r.dtp);return{from:Bt(r.from),to:Bt(r.to),kinds:L(r.kinds),label:m(r.label)??"",fields:x(r.fields).map(e=>{let t=k(e.lookup);return{toField:m(e.to_field)??"",fromFields:L(e.from_fields),kind:m(e.kind)??"",changes:R(e.changes)??!1,ruleType:m(e.rule_type),rule:u(e.rule),formula:u(e.formula),constant:typeof e.constant=="string"?e.constant:null,lookup:t?{object:m(t.object)??"",type:m(t.type)??""}:null,routine:nn(e.routine),steps:(Array.isArray(e.steps)?e.steps:[]).map(uo).filter(n=>!!n),role:m(e.role),edgeKind:m(e.edge_kind)}}),transformation:k(r.transformation)?Bt(r.transformation):null,routines:(Array.isArray(r.routines)?r.routines:[]).map(nn).filter(e=>!!e),dtp:i?{id:m(i.id)??"",technicalName:m(i.technical_name)??"",displayName:m(i.display_name)??"",type:m(i.type)??"",source:m(k(i.source)?.name)??"",sourceType:m(k(i.source)?.type)??"",target:m(k(i.target)?.name)??"",targetType:m(k(i.target)?.type)??"",sourceSystem:m(i.source_system)??"",extractionMode:m(i.extraction_mode)??"",settings:k(i.settings)??{},filters:x(i.filters).map(e=>({field:u(e.field)??u(e.name)??"",text:mo(e)})),filterNote:m(i.filter_note)}:null,transformations:x(r.transformations).map(e=>({...Bt(e),fromId:m(e.from_id)??"",toId:m(e.to_id)??""})),note:m(r.note)}}function on(r){return{id:m(r.id)??"",field:m(r.field)??"",svg:m(r.svg),renderer:m(r.renderer)??"none",reason:m(r.reason),nodes:x(r.nodes).map(i=>({id:m(i.id)??"",entityId:m(i.entity_id)??"",field:m(i.field)??"",technicalName:m(i.technical_name)??"",objectType:m(i.object_type)??"",subtype:m(i.subtype)??"",displayName:m(i.display_name)??"",objectLabel:m(i.object_label)??m(i.technical_name)??"",lane:m(i.lane)??"",depth:A(i.depth)??0})),edges:x(r.edges).map(i=>({fromId:m(i.from_id)??"",toId:m(i.to_id)??"",kind:m(i.kind)??"",label:m(i.label)??"",rule:m(i.rule)??"",changes:R(i.changes)??!1,ruleType:m(i.rule_type),formula:u(i.formula),constant:typeof i.constant=="string"?i.constant:null})),constants:x(r.constants).map(i=>({toId:m(i.to_id)??"",constant:m(i.constant)??""})),hops:x(r.hops).map(i=>({id:m(i.id)??"",field:m(i.field)??"",technicalName:m(i.technical_name)??"",objectType:m(i.object_type)??""})),complete:R(r.complete)??!0,truncated:R(r.truncated)??!1,note:m(r.note)}}var ho={direct:"Direct",copied:"Copied",renamed:"Renamed",formula:"Formula",constant:"Constant",routine:"Routine",read:"Lookup",time:"Time conversion",conversion:"Conversion",initial:"Initial value",noupdate:"No update",hierarchy:"Hierarchy"},Ft={direct:"=",copied:"=",renamed:"N",formula:"ƒ",constant:"1"},zt=r=>ho[r]??(r?r.charAt(0).toUpperCase()+r.slice(1):"—");var go="erpl-edge-close",fo="erpl-edge-open",$r=(r,i)=>ne(r,i).title,bo=(r,i)=>({name:"relate",id:r,lens:"fields",field:i}),se=class extends _{constructor(){super(...arguments);this.fromId="";this.toId="";this.failure="";this.request=0;this.wantsFocus=!1}willUpdate(e){["fromId","toId","transport"].some(t=>e.has(t))&&this.load()}async load(){let e=++this.request;if(this.detail=void 0,this.failure="",!(!this.transport||!this.fromId||!this.toId))try{let t=await this.transport.lineageEdge(this.fromId,this.toId);e===this.request&&(this.detail=t)}catch(t){e===this.request&&(this.failure=H(t))}}focus(){this.wantsFocus=!0,this.renderRoot.querySelector("h3")?.focus()}updated(){this.wantsFocus&&(this.renderRoot.querySelector("h3")?.focus(),(this.detail||this.failure)&&(this.wantsFocus=!1))}close(){this.dispatchEvent(new CustomEvent(go,{bubbles:!0,composed:!0}))}trace(e){B(this,bo(this.toId,e))}link(e,t){return a`<a href=${M(e)} @click=${n=>I(this,n,e)}>${t}</a>`}renderRoutine(e,t){let n=[e.className,e.method].filter(Boolean).join("=>");return e.code?a`<details><summary>${t}${n?a`: <span class="mono">${n}</span>`:c}</summary>
      <pre>${e.code}</pre></details>`:a`<div class="meta">${t}${n?a`: <span class="mono">${n}</span>`:c} · code not in the catalog</div>`}renderRule(e){let t=Ft[e.kind];return a`<div class=${e.changes?"changes":""}>
        ${t?a`<span class="sign" aria-hidden="true">${t}</span>`:c}${zt(e.kind)}
        ${e.changes?a`<span class="meta"> · changes the value</span>`:c}
      </div>
      ${e.formula?a`<div class="rule-detail mono">${e.formula}</div>`:c}
      ${e.constant!==null?a`<div class="rule-detail">Constant <span class="mono">${e.constant||"(empty)"}</span></div>`:c}
      ${e.lookup?a`<div class="rule-detail">Reads <span class="mono">${e.lookup.object}</span>${e.lookup.type?` (${e.lookup.type})`:""}</div>`:c}
      ${e.steps.length?a`<div class="rule-detail meta">then ${e.steps.join(", ")}</div>`:c}
      ${e.routine?a`<div class="rule-detail">${this.renderRoutine(e.routine,"Routine")}</div>`:c}
      ${e.role?a`<div class="rule-detail meta">${X(e.role)}</div>`:c}`}renderFields(e){if(!e.fields.length)return c;let t=(n,s)=>{n.key==="Enter"&&n.target===n.currentTarget&&this.trace(s)};return a`<section aria-label="Fields">
      <table>
        <colgroup><col style="width:30%" /><col style="width:28%" /><col /></colgroup>
        <thead><tr><th scope="col">Target field</th><th scope="col">← Source field</th><th scope="col">Rule</th></tr></thead>
        <tbody>
          ${e.fields.map(n=>a`<tr class="field" @click=${s=>{s.target.closest("details, a")||this.trace(n.toField)}} @keydown=${s=>t(s,n.toField)}>
              <td><button class="trace" title="Trace ${n.toField}"
                aria-label="Trace ${n.toField} in ${e.to.technicalName}"
                @click=${s=>{s.stopPropagation(),this.trace(n.toField)}}>${n.toField}</button></td>
              <td class="mono">${n.fromFields.length?n.fromFields.join(", "):a`<span class="meta">none</span>`}</td>
              <td>${this.renderRule(n)}</td>
            </tr>`)}
        </tbody>
      </table>
      <p class="meta">Select a field to trace it hop by hop.</p>
    </section>`}renderDtp(e){let t=e.dtp;if(!t)return c;let n=[["DTP",this.link({name:"entity",id:t.id},$r(t.technicalName,t.displayName))],["Type",t.type],["Source",[t.source,t.sourceType&&`(${t.sourceType})`].filter(Boolean).join(" ")],["Target",[t.target,t.targetType&&`(${t.targetType})`].filter(Boolean).join(" ")],["Source system",t.sourceSystem],["Extraction mode",t.extractionMode&&X(t.extractionMode)],["Filter",t.filters.length?a`${t.filters.map(o=>a`<div><span class="mono">${o.field}</span> ${o.text}</div>`)}`:a`<span class="note">${t.filterNote??"none"}</span>`]],s=Object.entries(t.settings);return a`<section aria-label="Data transfer process">
      <div class="label caps">Data transfer process</div>
      <dl>${n.filter(([,o])=>o).map(([o,l])=>a`<dt>${o}</dt><dd>${l}</dd>`)}</dl>
      ${s.length?a`<details><summary>All settings</summary><dl>
            ${s.map(([o,l])=>a`<dt>${X(o)}</dt><dd class="mono">${typeof l=="object"?JSON.stringify(l):String(l)}</dd>`)}
          </dl></details>`:c}
      ${e.transformations.length?a`<p>The fields are mapped by ${e.transformations.map((o,l)=>a`${l?", ":""}<button class="link" @click=${()=>this.dispatchEvent(new CustomEvent(fo,{detail:{fromId:o.id,toId:o.toId},bubbles:!0,composed:!0}))}>
              ${$r(o.technicalName,o.displayName)}</button>`)}.</p>`:c}
    </section>`}render(){if(this.failure)return a`<header><h3 tabindex="-1">Arrow</h3>${this.renderClose()}</header>
        <p class="error" role="alert">Could not load this arrow: ${this.failure}</p>`;let e=this.detail;if(!e)return a`<header><h3 tabindex="-1">Arrow</h3>${this.renderClose()}</header><p class="meta">Loading…</p>`;let t=n=>a`${this.link({name:"entity",id:n.id},$r(n.technicalName,n.displayName))} <span class="type">${n.objectType}</span>`;return a`<header><h3 tabindex="-1">${e.label||"Link"}</h3>${this.renderClose()}</header>
      <p class="ends">${t(e.from)} → ${t(e.to)}</p>
      ${e.routines.length?a`<section aria-label="Routines">${e.routines.map(n=>this.renderRoutine(n,`${X(n.kind)} routine`))}</section>`:c}
      ${this.renderFields(e)}
      ${e.note?a`<p class="note">${e.note}</p>`:c}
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
    `],p([y({attribute:"from-id"})],se.prototype,"fromId",2),p([y({attribute:"to-id"})],se.prototype,"toId",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],se.prototype,"transport",2),p([v()],se.prototype,"detail",2),p([v()],se.prototype,"failure",2),se=p([C("erpl-edge-panel")],se);var vo="erpl-graph-state",an="(prefers-color-scheme: dark)",yo=.6,xo=1.25,qt=1.25,wo=240,$o=16;function ko({upstream:r,downstream:i}){return!r&&!i?"Not everything is shown: the lineage goes on beyond this graph.":`Not everything is shown: ${[r&&`${r} upstream`,i&&`${i} downstream`].filter(Boolean).join(" and ")} objects are left out.`}function kr(){let r=document.documentElement.dataset.theme;return r==="light"||r==="dark"?r:window.matchMedia?.(an).matches?"dark":"light"}var z=class extends _{constructor(){super();this.entityId="";this.direction="both";this.depth=3;this.thumbnail=!1;this.resizable=!1;this.unavailable="";this.zoom=null;this.natural=0;this.naturalHeight=0;this.centred="";this.tall=0;this.height=new pe({name:"height.lineage",min:200,max:()=>window.innerHeight*3});this.request=0;this.onScheme=()=>void this.load();new xe(this,[this.height])}connectedCallback(){super.connectedCallback(),this.scheme=window.matchMedia?.(an),this.scheme?.addEventListener("change",this.onScheme)}disconnectedCallback(){this.scheme?.removeEventListener("change",this.onScheme),this.resize?.disconnect(),this.resize=void 0,super.disconnectedCallback()}willUpdate(e){["entityId","direction","depth","transport"].some(t=>e.has(t))&&(this.picture=void 0,this.unavailable="",this.zoom=null,this.arrow=void 0,this.load())}updated(){let e=this.resizable?this.height.size:void 0;this.toggleAttribute("data-sized",e!==void 0),e!==void 0&&this.style.setProperty("--graph-height",`${e}px`),this.size(),this.resizable&&(this.tall=this.renderRoot.querySelector(".canvas")?.offsetHeight??0);let t=this.unavailable?"none":this.picture?this.picture.diagram.edges.length?"ready":"empty":"loading";this.dataset.state!==t&&(this.dataset.state=t,this.dispatchEvent(new CustomEvent(vo,{detail:t})))}size(){let e=this.renderRoot.querySelector(".canvas"),t=this.picture?.svg;if(!e||!t||this.thumbnail||!this.natural)return;if(!this.resize&&typeof ResizeObserver<"u"){this.resize=new ResizeObserver(()=>this.zoom===null&&this.size()),this.resize.observe(this);let l=this.getRootNode().host;l&&this.resize.observe(l)}this.resize&&this.observed!==e&&(this.observed&&this.resize.unobserve(this.observed),this.resize.observe(e),this.observed=e),this.fitFrame(e);let n=e.clientWidth,s=this.scale(e);t.style.width=`${Math.round(this.natural*s)}px`;let o=this.zoom===null?`${n}x${this.highest(e)}`:this.centred;n&&(this.shown!==this.picture||this.centred!==o)&&(this.shown=this.picture,this.centred=o,this.centre(e))}fitFrame(e){let t=getComputedStyle(this),n=Number.parseFloat(t.getPropertyValue("--erpl-frame-height"));if(!n){e.style.maxHeight="";return}let s=Number.parseFloat(t.getPropertyValue("--erpl-graph-max-height"))||1/0,o=n-e.getBoundingClientRect().top-$o;e.style.maxHeight=`${Math.round(Math.max(wo,Math.min(s,o)))}px`}highest(e){return(this.resizable?this.height.size:void 0)??(Number.parseFloat(getComputedStyle(e).maxHeight)||0)}scale(e){if(this.zoom!==null)return this.zoom;let t=e?.clientWidth??0;if(!t)return 1;let n=this.highest(e),s=this.resizable?window.innerHeight-e.getBoundingClientRect().top:0;s>this.height.min&&(n=Math.min(n||s,s));let o=n&&this.naturalHeight?n/this.naturalHeight:1/0;return Math.min(xo,Math.max(yo,Math.min(t/this.natural,o)))}centre(e){let t=e.querySelector("polyline.dp-edge.selected")??e.querySelector("rect.current");if(!t)return;let n=t.getBoundingClientRect(),s=e.getBoundingClientRect();n.left>=s.left&&n.right<=s.right&&n.top>=s.top&&n.bottom<=s.bottom||(e.scrollLeft+=n.left+n.width/2-(s.left+s.width/2),e.scrollTop+=n.top+n.height/2-(s.top+s.height/2))}zoomBy(e){let t=this.renderRoot.querySelector(".canvas"),n=this.scale(t)*e;this.zoom=Math.min(4,Math.max(.2,Math.round(n*100)/100))}fit(){this.zoom=null,this.centred=""}async load(){let e=++this.request,{transport:t,entityId:n,direction:s,depth:o}=this;if(!(!t||!n))try{let l=await t.lineageDiagram(n,{direction:s,maxDepth:o,variant:kr()});if(e!==this.request)return;let d=l.renderer!=="none"&&l.svg?Lt(l.svg):null;if(!d){this.picture=void 0,this.unavailable=l.reason??"the server sent no picture";return}this.unavailable="",this.picture={diagram:l,svg:this.prepare(d,l)}}catch(l){if(e!==this.request)return;this.picture=void 0,this.unavailable=l instanceof Error?l.message:String(l)}}prepare(e,t){this.natural=Number.parseFloat(e.getAttribute("width")??"")||0,this.naturalHeight=Number.parseFloat(e.getAttribute("height")??"")||0,e.removeAttribute("height"),e.setAttribute("width","100%"),e.setAttribute("role","group"),e.setAttribute("aria-label",e.getAttribute("data-summary")??"Lineage diagram");let n=new Map(t.nodes.map(s=>[s.id,s]));for(let s of e.querySelectorAll("rect[data-node]")){let o=n.get(s.getAttribute("data-node"));if(!o||(o.id===this.entityId&&(s.classList.add("current"),s.setAttribute("aria-current","true")),this.thumbnail))continue;s.setAttribute("tabindex","0"),s.setAttribute("role","link");let l=o.displayName===o.technicalName?"":o.displayName;s.setAttribute("aria-label",[o.technicalName,o.subtype||o.objectType,l].filter(Boolean).join(", "))}return this.thumbnail||this.prepareArrows(e,t),e}prepareArrows(e,t){let n=new Map(t.nodes.map(l=>[l.id,br(l.technicalName)&&l.displayName?l.displayName:l.technicalName])),s=new Set(t.edges.map(l=>`${l.fromId}>${l.toId}`)),o=new Map;for(let l of e.querySelectorAll("text.dp-edge-label"))o.set(`${l.getAttribute("data-from")}>${l.getAttribute("data-to")}`,l.textContent??"");for(let l of e.querySelectorAll("[data-from][data-to]")){let d=`${l.getAttribute("data-from")}>${l.getAttribute("data-to")}`;if(!s.has(d)||(l.setAttribute("data-arrow",d),l.localName==="text"&&l.removeAttribute("pointer-events"),l.localName!=="polyline"||!l.classList.contains("dp-edge")))continue;let h=l.cloneNode(!1);h.removeAttribute("class"),h.classList.add("edge-hit"),h.removeAttribute("tabindex"),h.setAttribute("stroke-width","14"),h.setAttribute("aria-hidden","true"),l.before(h);let[b,g]=[l.getAttribute("data-from"),l.getAttribute("data-to")],f=o.get(d)||"link";l.setAttribute("tabindex","0"),l.setAttribute("role","button"),l.setAttribute("aria-label",`${f}: ${n.get(b)??b} to ${n.get(g)??g}. Show its fields`)}this.markArrow(e)}markArrow(e=this.picture?.svg){if(!e)return;let t=this.arrow?`${this.arrow.fromId}>${this.arrow.toId}`:"";for(let n of e.querySelectorAll("[data-arrow]"))n.classList.toggle("selected",n.getAttribute("data-arrow")===t)}async showArrow(e,t){if(this.arrow=e,this.markArrow(),!e||!t)return;await this.updateComplete;let n=this.renderRoot.querySelector("erpl-edge-panel");await n?.updateComplete,n?.focus()}closeArrow(){let e=this.arrow&&`${this.arrow.fromId}>${this.arrow.toId}`;if(this.showArrow(void 0,!1),!e)return;[...this.picture?.svg.querySelectorAll("polyline.dp-edge[data-arrow]")??[]].find(n=>n.getAttribute("data-arrow")===e)?.focus()}open(e){let t=e.target.closest("[data-arrow]");if(t&&!this.thumbnail){let[o,l]=[t.getAttribute("data-from"),t.getAttribute("data-to")];e.preventDefault(),this.showArrow({fromId:o,toId:l},e instanceof KeyboardEvent);return}let s=e.target.closest("rect[data-node]")?.getAttribute("data-node");this.thumbnail||!s||!this.picture?.diagram.nodes.some(o=>o.id===s)||(e.preventDefault(),B(this,{name:"entity",id:s}))}onKey(e){e.key==="Enter"||e.key===" "?this.open(e):e.key==="+"||e.key==="="?this.zoomBy(qt):e.key==="-"?this.zoomBy(1/qt):e.key==="0"?this.fit():e.key==="Escape"&&this.arrow&&this.closeArrow()}render(){if(this.unavailable)return this.thumbnail?c:a`<p class="meta note">No graph: ${this.unavailable}</p><slot name="fallback"></slot>`;let e=this.picture;if(!e)return this.transport&&this.entityId?a`<p class="meta">Loading…</p>`:c;let{diagram:t,svg:n}=e;if(this.thumbnail){let s={name:"relate",id:this.entityId,lens:"lineage",view:"graph"};return a`<a href=${M(s)} aria-label="Open the lineage graph"
        @click=${o=>I(this,o,s)}><div class="canvas">${n}</div>
        ${t.truncated?a`<span class="meta">Cut off: open the full graph</span>`:c}</a>`}return a`<div class="tools" role="group" aria-label="Zoom">
        <button type="button" aria-label="Zoom out" title="Zoom out (-)" @click=${()=>this.zoomBy(1/qt)}>−</button>
        <button type="button" aria-label="Zoom in" title="Zoom in (+)" @click=${()=>this.zoomBy(qt)}>+</button>
        <button type="button" aria-label="Fit to view" title="Fit to view (0)" @click=${()=>this.fit()}>Fit</button>
      </div>
      <div class="body ${this.arrow?"with-panel":""}">
        <div class="canvas" tabindex="0" aria-label="Lineage graph; plus, minus and 0 zoom; select an arrow for its fields"
          @click=${this.open} @keydown=${this.onKey}>${n}</div>
        ${this.arrow?a`<erpl-edge-panel role="region" aria-label="Fields of the arrow" from-id=${this.arrow.fromId}
              to-id=${this.arrow.toId} .transport=${this.transport}
              @keydown=${s=>s.key==="Escape"&&this.closeArrow()}
              @erpl-edge-close=${()=>this.closeArrow()}
              @erpl-edge-open=${s=>void this.showArrow(s.detail,!0)}></erpl-edge-panel>`:c}
      </div>
      ${this.resizable?a`<erpl-splitter pane="above" label="Resize lineage graph height" .panel=${this.height}
            .now=${this.tall} .limit=${this.height.max}></erpl-splitter>`:c}
      ${t.edges.length?c:a`<p class="meta note">No data flow is recorded for this entity.</p>`}
      ${t.truncated?a`<p class="meta note">${ko(t.omitted)}</p>`:c}`}};z.styles=[S,T`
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
    `],p([y({attribute:"entity-id"})],z.prototype,"entityId",2),p([y()],z.prototype,"direction",2),p([y({type:Number})],z.prototype,"depth",2),p([y({type:Boolean,reflect:!0})],z.prototype,"thumbnail",2),p([y({type:Boolean,reflect:!0})],z.prototype,"resizable",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],z.prototype,"transport",2),p([v()],z.prototype,"picture",2),p([v()],z.prototype,"unavailable",2),p([v()],z.prototype,"zoom",2),p([v()],z.prototype,"arrow",2),p([v()],z.prototype,"tall",2),z=p([C("erpl-lineage-graph")],z);var we=(r,i)=>r<i?-1:r>i?1:0;function _o(r,i){return i==="from"?{id:r.fromId,name:r.fromTechnicalName,title:r.fromDisplayName,objectType:r.fromObjectType??"",subtype:r.fromSubtype}:{id:r.toId,name:r.toTechnicalName,title:r.toDisplayName,objectType:r.toObjectType??"",subtype:r.toSubtype}}function je(r){let i=new Map;for(let{edge:e,side:t}of r){let n=_o(e,t),s=e.resolution==="resolved"?"":e.resolution,o=s!==""||n.name===null,l=i.get(n.id);l?(l.kinds=[...new Set([...l.kinds,...e.kinds])],o||Object.assign(l,{unsure:o,resolution:s})):i.set(n.id,{...n,kinds:[...new Set(e.kinds)],unsure:o,resolution:s,edge:e,side:t})}return[...i.values()]}var Le=(r,i)=>Ye(r.objectType,r.subtype??i.get(r.id)),Ut=r=>[...new Set(r.kinds.map(Qr))].join(", "),_r=r=>r.resolution?`${Ut(r)} · ${r.resolution}`:Ut(r),$e=r=>r.name===null?r.id:ne(r.name,r.title).title;function ut(r,i){return[...r].sort((e,t)=>we(Le(e,i),Le(t,i))||we($e(e),$e(t)))}function Vt(r,i,e){let t=[$e(r),r.name,r.title,Le(r,i),_r(r)].join(" ").toLowerCase();return e.toLowerCase().split(/\s+/).every(n=>t.includes(n))}async function Ht(r,i){let e=[...De].filter(n=>i.some(s=>s.objectType===n&&!s.subtype&&s.name!==null)),t=await Promise.all(e.map(n=>Oi(r,n)));return new Map(t.flatMap(n=>[...n]))}var Xe=class extends _{constructor(){super(...arguments);this.code=""}updated(){this.title=Ei(this.code)}render(){return a`${this.code}`}};Xe.styles=[S,T`
      :host { display: inline-block; flex: none; padding: 0 5px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-xs); font-size: 10px; font-weight: 600; line-height: 1.6;
        letter-spacing: 0.02em; color: var(--ink-muted); white-space: nowrap; vertical-align: 1px; }
      :host([code='']) { display: none; }
    `],p([y()],Xe.prototype,"code",2),Xe=p([C("erpl-type-badge")],Xe);function ln(r){return[{label:"System",value:m(r.system_sid)},{label:r.domain==="BW"?"InfoArea":"Package",value:m(r.package_or_infoarea)},{label:"Changed by",value:m(r.changed_by)},{label:"Changed at",value:ce(m(r.changed_at))},{label:"Extracted",value:ce(m(r.extracted_at))}].filter(i=>!!i.value)}function dn(r,i){return ut(r,i).map(e=>cn(e,Ut(e),i))}function cn(r,i,e){let t=r.name===null?"Not in the catalog":ne(r.name,r.title).detail||void 0;return{id:r.name===null?null:r.id,name:$e(r),what:i,code:Le(r,e),title:t,unsure:r.name===null}}function pn(r,i){let e=new Map,t=new Map;for(let n of r){let s=n.depth??1;n.toId!==i&&(!t.has(n.toId)||s<e.get(n.toId))&&(t.set(n.toId,n),e.set(n.toId,s))}return{rows:je([...t.values()].map(n=>({edge:n,side:"to"}))),hops:e}}function un({rows:r,hops:i},e){return ut(r,e).map(t=>{let n=i.get(t.id);return cn(t,`${n} ${n===1?"hop":"hops"}`,e)})}var mn=500,hn=3,To=2,gn=20,Co=8,U=class extends _{constructor(){super(...arguments);this.entityId="";this.noLineage=!1;this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.pictured=!1;this.subtypes=new Map;this.filters={};this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1,this.pictured=!1,this.filters={},this.subtypes=new Map;let{transport:t,entityId:n}=this;if(!t||!n)return;let s=async(h,b)=>{try{let g=await b();e===this.request&&(this.loaded={...this.loaded,[h]:g})}catch(g){let f=H(g);e===this.request&&(this.failures={...this.failures,[h]:f})}};s("provenance",async()=>ln(await t.callTool("catalog_get",{id:n,sections:["all"]})));let o=Promise.all([Ge(h=>t.edgesFrom(n,{maxResults:mn,cursor:h})),Ge(h=>t.edgesTo(n,{maxResults:mn,cursor:h}))]),l=async h=>{let b=await Ht(t,h);e===this.request&&b.size&&(this.subtypes=new Map([...this.subtypes,...b]))},d=async h=>{let b=je(It(h,...await o));return l(b),b};s("depends-on",()=>d("depends-on")),s("used-by",()=>d("used-by")),s("downstream",async()=>{let h=await t.lineage(n,{maxDepth:hn});e===this.request&&(this.truncated=h.truncated);let b=pn(h.chain,n);return l(b.rows),b}),s("drivers",async()=>(await t.driverTree(n)).filter(h=>h.formula).map(h=>({id:null,name:h.name,what:h.formula,mono:!0})))}renderRow(e){let t=e.id===null?null:{name:"entity",id:e.id},n=t?a`<a class="name mono" href=${M(t)}
          @click=${s=>I(this,s,t)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"} ${e.unsure?"unsure":""}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line"><span class="who">${n} ${e.code?a`<erpl-type-badge code=${e.code}></erpl-type-badge>`:c}</span><span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:c}
    </li>`}renderList(e,t){if(!t.length)return a`<p class="muted">None</p>`;let n=this.expanded.has(e)||t.length<=gn;return a`<ul>${(n?t:t.slice(0,gn)).map(s=>this.renderRow(s))}</ul>
      ${n?c:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${t.length}</button>`}`}renderRelated(e,t,n,s){let o=this.filters[e]??"",l=o?n.filter(d=>Vt(d,this.subtypes,o)):n;return a`${n.length>Co?a`<input type="search" aria-label="Filter ${t}" placeholder="Filter ${n.length} by name or type"
            .value=${o} @input=${d=>this.filters={...this.filters,[e]:d.target.value}} />`:c}
      ${n.length&&!l.length?a`<p class="muted">No match</p>`:this.renderList(e,s(l))}`}renderSection(e,t,n,s){let o=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${t}></erpl-section-label>
      ${o!==void 0?a`<p class="error" role="alert">Could not load: ${o}</p>`:n===void 0?a`<p class="muted">Loading…</p>`:s(n)}
    </section>`}renderEdges(e,t){return this.renderSection(e,t,this.loaded[e],n=>this.renderRelated(e,t,n,s=>dn(s,this.subtypes)))}renderDownstream(){let e=this.loaded["used-by"]?.length??0;return this.renderSection("downstream","Downstream",this.loaded.downstream,t=>a`${this.renderRelated("downstream","Downstream",t.rows,n=>un({rows:n,hops:t.hops},this.subtypes))}
      ${this.truncated?a`<p class="meta">The data flow continues beyond ${hn} hops.</p>`:c}
      ${!t.rows.length&&e?a`<p class="meta pointer">No data flows on from here; see Used by (${e}) above.</p>`:c}`)}render(){if(!this.entityId||!this.transport)return c;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,t=>a`<erpl-kv-table .entries=${t}></erpl-kv-table>`)}
      ${this.noLineage?c:a`<section data-section="lineage" ?hidden=${!this.pictured}>
            ${this.pictured?a`<erpl-section-label text="Lineage"></erpl-section-label>`:c}
            <erpl-lineage-graph thumbnail entity-id=${this.entityId} direction="both" depth=${To}
              .transport=${this.transport}
              @erpl-graph-state=${t=>this.pictured=t.detail==="ready"}
            ></erpl-lineage-graph>
          </section>`}
      ${this.renderEdges("depends-on","Depends on")} ${this.renderEdges("used-by","Used by")}
      ${this.renderDownstream()}
      ${e?this.renderSection("drivers","Drivers",this.loaded.drivers,t=>this.renderList("drivers",t)):c}`}};U.styles=[S,T`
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
    `],p([y({attribute:"entity-id"})],U.prototype,"entityId",2),p([y({type:Boolean,attribute:"no-lineage"})],U.prototype,"noLineage",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],U.prototype,"transport",2),p([v()],U.prototype,"loaded",2),p([v()],U.prototype,"failures",2),p([v()],U.prototype,"expanded",2),p([v()],U.prototype,"truncated",2),p([v()],U.prototype,"pictured",2),p([v()],U.prototype,"subtypes",2),p([v()],U.prototype,"filters",2),U=p([C("erpl-entity-rail")],U);var fn={infoarea:["InfoArea","InfoAreas"],package:["Package","Packages"]};function ke(r){if(!r)return"";let i=new Map;for(let e of r.split(",")){let[t,n]=e.split(/:(.*)/s);if(!n||!fn[t])return r;i.set(t,[...i.get(t)??[],n])}return[...i].map(([e,t])=>`${fn[e][t.length>1?1:0]} ${t.join(", ")}`).join(" · ")}var So=100,Ao=50,Ro=150,Eo=30,bn=new WeakMap,D=class extends _{constructor(){super(...arguments);this.selectedId="";this.domain="";this.query="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.only=null;this.chips=[];this.scope="";this.error="";this.searches=0;this.revealed=""}willUpdate(e){if(e.has("transport")){let t=this.transport&&bn.get(this.transport);this.types=void 0,this.listings=t?.listings??new Map,this.toggled=t?.toggled??new Set,this.text=t?.text??"",this.only=t?.only??null,this.hits=null,this.chips=[],this.revealed="",this.watch(),this.loadTree(),t&&t.revision!==this.transport?.revision&&this.reread()}e.has("query")&&this.query&&(this.text=this.query.trim()),(e.has("transport")||e.has("domain")||e.has("query"))&&this.text&&this.runSearch()}updated(){if(this.transport){let{text:t,only:n,toggled:s,listings:o}=this;bn.set(this.transport,{text:t,only:n,toggled:s,listings:o,revision:this.transport.revision})}let{reveal:e}=this;e&&e.id===this.selectedId&&this.revealed!==e.id&&this.types&&!this.text&&(this.revealed=e.id,this.open(e))}async open({id:e,domain:t,objectType:n,objectSubtype:s}){let o=`${t}/${n}`,l=s?`${o}/${s}`:o,d={domain:t,objectType:n,...s&&{objectSubtype:s}},h=new Set(this.toggled).add(o).add(l);h.delete(t),this.toggled=h;for(let b=0;b<Eo;b++){let g=this.listings.get(l);if(g?.entities.some(f=>f.id===e)||g?.nextCursor===null||(await this.loadRows(l,d),this.listings.get(l)===g))break}await this.updateComplete,this.renderRoot.querySelector('[aria-current="page"]')?.scrollIntoView?.({block:"nearest"})}watch(){this.unwatch?.(),this.unwatch=this.transport?.onInvalidate?.(()=>{this.loadTree(),this.reread(),this.text&&this.runSearch()})}async reread(){let e=[...this.listings];this.listings=new Map,await Promise.all(e.map(([t,n])=>this.loadRows(t,n.options)))}connectedCallback(){super.connectedCallback(),this.hasUpdated&&this.watch()}disconnectedCallback(){super.disconnectedCallback(),this.unwatch?.(),clearTimeout(this.timer),this.timer=void 0}async attempt(e,t=()=>!0){this.error="";try{await e()}catch(n){t()&&(this.error=n instanceof Error?n.message:String(n))}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[t,n]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=t,this.subtypes=n)})}loadRows(e,t){let n=this.transport;if(n)return this.attempt(async()=>{let s=this.listings.get(e),o=await n.search("",{...t,maxResults:So,cursor:s?.nextCursor??void 0});n!==this.transport||this.listings.get(e)!==s||(this.listings=new Map(this.listings).set(e,{entities:[...s?.entities??[],...o.hits.map(l=>l.entity)],nextCursor:o.hasMore?o.nextCursor:null,options:t}))},()=>n===this.transport)}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let t=++this.searches,n=this.transport,s=this.text,o=e?this.hits:null;if(!s||!n){this.hits=null,this.only=null,this.chips=[],this.error="";return}e||this.loadChips(t,n,s),await this.attempt(async()=>{let l=await n.search(s,{domain:this.domain||void 0,objectType:this.only?.objectType,objectSubtype:this.only?.objectSubtype,maxResults:Ao,cursor:o?.nextCursor??void 0});t===this.searches&&(!l.hits.length&&!o&&this.loadScope(n),this.hits={similar:l.hits.length>0&&l.hits.every(d=>d.similar)&&(o?.similar??!0),entities:[...o?.entities??[],...l.hits.map(d=>d.entity)],nextCursor:l.hasMore?l.nextCursor:null,run:t})},()=>t===this.searches)}async loadChips(e,t,n){try{let[s,o]=await Promise.all([t.objectTypes(n),t.objectSubtypes(n)]);if(e!==this.searches)return;let l=b=>b.filter(g=>!this.domain||g.domain===this.domain),d=new Map,h=(b,g,f)=>{let w=Ye(b,f),$=d.get(w)??{objectType:b,objectSubtype:f,count:0};d.set(w,{...$,count:$.count+g})};for(let b of l(s)){let g=o.filter(f=>f.domain===b.domain&&f.objectType===b.objectType);(!De.has(b.objectType)||b.count>g.reduce((f,w)=>f+w.count,0))&&h(b.objectType,b.count)}for(let b of l(o))De.has(b.objectType)&&h(b.objectType,b.count,b.objectSubtype);this.chips=[...d.values()].sort((b,g)=>+!De.has(b.objectType)-+!De.has(g.objectType))}catch{e===this.searches&&(this.chips=[])}}async loadScope(e){try{this.scope=ke((await e.stats()).cacheSyncedScope)}catch{this.scope=""}}narrow(e){this.only=e,this.runSearch()}onInput(){this.text=this.input.value.trim(),this.only=null,clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),Ro)}toggle(e,t){let n=new Set(this.toggled);n.delete(e)||n.add(e),this.toggled=n,t&&n.has(e)&&!this.listings.has(e)&&t()}onKeyDown(e){let t=[...this.renderRoot.querySelectorAll("[data-item]")],n=e.composedPath()[0],s=t.indexOf(n),{key:o}=e;if(o==="ArrowDown")t[Math.min(s+1,t.length-1)]?.focus();else if(o==="ArrowUp"&&s>=0)(t[s-1]??this.input).focus();else if(o==="Enter"&&n===this.input)this.timer!==void 0?this.runSearch():this.hits?.run===this.searches&&this.hits.entities[0]&&B(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&n.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&n.getAttribute("aria-expanded")==="true")n.click();else return;e.preventDefault()}renderRow(e,t,n=!1){let s={name:"entity",id:e.id},{title:o,detail:l,mono:d}=ne(e.technicalName,e.displayName);return a`<a
      class="item row level-${t}"
      data-item
      href=${M(s)}
      aria-current=${e.id===this.selectedId?"page":c}
      @click=${h=>I(this,h,s)}
    >
      <span class="line">
        <span class="label ${d?"mono":""}">${o}</span>
        ${n?a`<erpl-type-badge code=${Ye(e.objectType,e.objectSubtype)}></erpl-type-badge>`:c}
        ${e.isCurated?a`<span class="curated" title="Curated: has business context">Curated</span>`:c}
      </span>
      ${l?a`<span class="meta" title=${l}>${l}</span>`:c}
    </a>`}renderMore(e,t){return a`<button class="item more level-${e}" data-item @click=${t}>Show more</button>`}renderNode(e,t,n,s,o,l,d=""){return a`<button
      class="item node level-${s}"
      data-item
      aria-expanded=${String(o)}
      @click=${()=>this.toggle(e,l)}
    >
      <span class="name">${t}${d&&d!==t?a` <span class="meta code">${d}</span>`:c}</span><span class="meta">${n}</span>
    </button>`}renderListing(e,t,n,s){let o=this.listings.get(e);if(!o)return c;let l=s?o.entities.filter(s):o.entities;return a`${l.map(d=>this.renderRow(d,n))}
    ${o.nextCursor!==null?this.renderMore(n,()=>this.loadRows(e,t)):c}`}renderType({domain:e,objectType:t,count:n}){let s=`${e}/${t}`,o=this.toggled.has(s),l={domain:e,objectType:t},d=this.subtypes.filter(g=>g.domain===e&&g.objectType===t).sort((g,f)=>Ai(t,g.objectSubtype,f.objectSubtype)),h=n>d.reduce((g,f)=>g+f.count,0),b=h?()=>this.loadRows(s,l):void 0;return a`${this.renderNode(s,Si(t),n,1,o,b,t)}
    ${o?a`${d.map(g=>{let f=`${s}/${g.objectSubtype}`,w={...l,objectSubtype:g.objectSubtype},$=this.toggled.has(f);return a`${this.renderNode(f,Ri(t,g.objectSubtype)??g.objectSubtype,g.count,2,$,()=>this.loadRows(f,w),g.objectSubtype)}
          ${$?this.renderListing(f,w,3):c}`})}
        ${h?this.renderListing(s,l,2,g=>!g.objectSubtype):c}`:c}`}renderTree(){if(!this.types)return c;let e=this.types.filter(t=>!this.domain||t.domain===this.domain);return e.length?[...new Set(e.map(t=>t.domain))].map(t=>{let n=e.filter(l=>l.domain===t),s=!this.toggled.has(t),o=n.reduce((l,d)=>l+d.count,0);return a`${this.renderNode(t,t,o,0,s)}
      ${s?n.map(l=>this.renderType(l)):c}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderChips(){if(this.chips.length<2&&!this.only)return c;let e=(t,n)=>t?.objectType===n.objectType&&t?.objectSubtype===n.objectSubtype;return a`<div class="chips" role="group" aria-label="Narrow to a type">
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
      ${this.scope?a`<p>Only what was synced is here: ${this.scope}.</p>`:c}
    </div>`}renderHits(e){return a`${this.renderChips()}
    ${e.similar?a`<p class="note">No exact match for “${this.text}”. Similar names:</p>`:c}
    ${e.entities.length?e.entities.map(t=>this.renderRow(t,0,!0)):this.renderNoHits()}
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
            <a href=${M({name:"discover"})} @click=${e=>I(this,e,{name:"discover"})}>All domains</a>
          </div>`:c}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};D.styles=[S,T`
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
    `],p([y({attribute:"selected-id"})],D.prototype,"selectedId",2),p([y()],D.prototype,"domain",2),p([y()],D.prototype,"query",2),p([y({attribute:!1})],D.prototype,"reveal",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],D.prototype,"transport",2),p([v()],D.prototype,"types",2),p([v()],D.prototype,"subtypes",2),p([v()],D.prototype,"toggled",2),p([v()],D.prototype,"listings",2),p([v()],D.prototype,"text",2),p([v()],D.prototype,"hits",2),p([v()],D.prototype,"only",2),p([v()],D.prototype,"chips",2),p([v()],D.prototype,"scope",2),p([v()],D.prototype,"error",2),p([Wr("input")],D.prototype,"input",2),D=p([C("erpl-catalog-explorer")],D);var Be=class extends _{willUpdate(i){i.has("transport")&&this.load()}async load(){this.stats=void 0;try{this.stats=await this.transport?.stats()}catch{}}render(){let i=this.stats,e=ke(i?.cacheSyncedScope);return a`
      <p class="muted">Select an object to see its details.</p>
      <p>This catalog is a local, read-only copy of the metadata of your SAP system: what each object is,
        where its data comes from, what uses it, and the business context added here.</p>
      ${i?a`<p class="muted">${i.entityCount} objects${i.systemSid?` from ${i.systemSid}`:""}${e?` · synced: ${e}`:c}</p>`:c}
      <erpl-section-label text="Glossary"></erpl-section-label>
      <dl>
        ${fr.map(t=>a`<dt><erpl-type-badge code=${t.code}></erpl-type-badge></dt><dd>${t.meaning}</dd>`)}
      </dl>`}};Be.styles=[S,T`
      :host { max-width: 640px; padding: var(--space-page-padding); }
      p { margin-bottom: var(--space-sm); }
      erpl-section-label { margin: var(--space-lg) 0 var(--space-xs); }
      dl { display: grid; grid-template-columns: 80px minmax(0, 1fr); gap: var(--space-xs) var(--space-sm); margin: 0; }
      dd { margin: 0; color: var(--ink-muted); }
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],Be.prototype,"transport",2),p([v()],Be.prototype,"stats",2),Be=p([C("erpl-catalog-start")],Be);var Oo=320,No=1100,oe=class extends _{constructor(){super();this.selectedId="";this.domain="";this.browsing=!1;this.explorer=new pe({name:"width.explorer",initial:276,min:200,max:()=>Math.min(560,this.room-(window.innerWidth>=No?this.rail.min:0))});this.rail=new pe({name:"width.rail",initial:300,min:220,max:()=>Math.min(window.innerWidth*.6,this.room-(this.explorer.collapsed?0:this.explorer.size))});new xe(this,[this.explorer,this.rail]),this.addEventListener(Rt,e=>this.shown=e.detail)}get room(){return(this.clientWidth||window.innerWidth)-Oo-2}willUpdate(e){e.has("selectedId")&&(this.browsing=!1)}updated(){this.style.setProperty("--explorer-width",`${this.explorer.collapsed?0:this.explorer.size}px`),this.style.setProperty("--rail-width",`${this.rail.collapsed?0:this.rail.size}px`),this.toggleAttribute("data-explorer-collapsed",this.explorer.collapsed),this.toggleAttribute("data-rail-collapsed",this.rail.collapsed)}renderMissing(){let e={name:"discover"};return a`<a href=${M(e)} @click=${t=>I(this,t,e)}>Back to Discover</a>`}render(){let e=this.shown?.id===this.selectedId?this.shown.entity:void 0,t=e===null;return a`${this.selectedId?a`<button type="button" class="browse" aria-expanded=${String(this.browsing)}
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
      ${this.selectedId?a`<div class="detail ${t?"alone":""}">
            <main>
              <erpl-entity-page entity-id=${this.selectedId} .transport=${this.transport}>
                <div slot="missing">${this.renderMissing()}</div>
              </erpl-entity-page>
            </main>
            ${t?c:a`<erpl-splitter label="Resize details panel" pane="after" collapsible="details panel"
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
    `],p([y({attribute:"selected-id",reflect:!0})],oe.prototype,"selectedId",2),p([y()],oe.prototype,"domain",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],oe.prototype,"transport",2),p([v()],oe.prototype,"shown",2),p([v()],oe.prototype,"browsing",2),oe=p([C("erpl-discover")],oe);var xn=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"csv",title:"CSV",badge:"table",text:"One row per object, for a spreadsheet."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],vn=(r,i)=>r.includes(i)?r:[...r,i].sort(we);function wn(r,i,e=[]){let t=new Map,n={key:"all",name:"Whole catalog",kind:"all",sid:"",sids:[],domains:[],count:0,members:0},s=(l,d,h,b)=>{l.domains=vn(l.domains,d),h&&(l.sids=vn(l.sids,h)),l.sid=l.sids.length===1?l.sids[0]:"",l.count+=b,l.members+=b};for(let l of r){let d=m(l.domain)??"",h=m(l.system_sid)??"",b=typeof l.count=="number"?l.count:1;s(n,d,h,b);let g=m(l.package_or_infoarea);if(!g)continue;let f=d==="BW"?"infoarea":"package",w=`${f} ${i?h:""} ${g}`,$=t.get(w);$||t.set(w,$={key:w,name:g,kind:f,sid:"",sids:[],domains:[],count:0,members:0}),s($,d,h,b)}for(let l of e){let d=i?m(l.system_sid)??"":"",h=t.get(`${m(l.kind)} ${d} ${m(l.package_or_infoarea)}`);h&&typeof l.total=="number"&&typeof l.members=="number"&&(h.count+=l.total-l.members)}let o=[...t.values()].sort((l,d)=>we(l.domains[0],d.domains[0])||we(l.name,d.name)||we(l.sid,d.sid));return n.count?[...o,n]:o}function $n(r){let i=r.next_cursor;return{hits:x(r.hits),next:r.has_more===!0&&typeof i=="number"?i:null}}var yn=r=>/^[\w./-]+$/.test(r)?r:`'${r.replaceAll("'","'\\''")}'`;function kn(r,i,e){let t=r.kind==="infoarea"?"--infoarea":"--package";return`erpl-adt catalog build --sid ${yn(i||"<SID>")} ${t} ${yn(r.name)} --format ${e}`}var Mo=1e3,Tr=class{constructor(){this.lists=new Map;this.warnings=new Set}add(i){let e=JSON.parse(i);if(!P(e))throw new Error("the server sent no JSON document");this.head??=e;for(let[t,n]of Object.entries(e)){if(!Array.isArray(n)){this.head[t]||(this.head[t]=n);continue}if(t in this.head||(this.head[t]=[]),t==="warnings"){n.forEach(o=>this.warnings.add(String(o)));continue}let s=this.lists.get(t)??[];this.lists.set(t,s),n.length&&s.push(JSON.stringify(n).slice(1,-1))}}text(){let i=[...this.warnings].filter(t=>!(t.startsWith("tables is empty")&&this.lists.get("tables")?.length));return`{${Object.entries(this.head??{}).map(([t,n])=>{let s=t==="warnings"?JSON.stringify(i):Array.isArray(n)?`[${(this.lists.get(t)??[]).join(",")}]`:JSON.stringify(n);return`${JSON.stringify(t)}:${s}`}).join(",")}}`}};async function _n(r,i,e,t){let n=i.format==="json"||i.format==="openmetadata",s=new Tr,o=[],l=0,d,h;for(;;){let b=await r({...i,...e&&{limit:Mo},...l&&{offset:l}});h??=b;let g=typeof b.entity_count=="number"?b.entity_count:void 0;g!==void 0&&(d=(d??0)+g);let f=b.truncated===!0&&e?b.next_offset:void 0,w=typeof f=="number"&&f>l;if(b.truncated===!0&&!w)throw new Error(`the server sent only ${d} of ${b.total_entities} objects; narrow the scope`);let $=String(b.text??"");if(!w&&!l?o.push($):n?s.add($):o.push(l?$.slice($.indexOf(`
`)+1):$),!w)break;l=f,t(d??l,Number(b.total_entities))}return{text:n&&l?s.text():o.join(""),filename:m(h.filename),mimeType:m(h.mime_type),count:d}}var Po=500,Io={infoarea:"InfoArea",package:"Package",all:"all objects, also those without package or InfoArea"};function Do(r,i,e){let t=URL.createObjectURL(new Blob([i],{type:e})),n=document.createElement("a");n.href=t,n.download=r,n.click(),setTimeout(()=>URL.revokeObjectURL(t))}var F=class extends _{constructor(){super(...arguments);this.entityId="";this.curation=!0;this.saving=!1;this.progress="";this.error="";this.bySystem=!1;this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async hits(e){if((await e.toolArguments?.("catalog_stats").catch(()=>[]))?.includes("scopes")){let o=await e.callTool("catalog_stats",{scopes:!0});return{hits:x(o.scopes),totals:x(o.scope_totals)}}let n=[],s;do{let o=$n(await e.callTool("catalog_search",{query:"",max_results:Po,cursor:s}));n.push(...o.hits),s=o.next??void 0}while(s!==void 0&&e===this.transport);return{hits:n}}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let{hits:t,totals:n}=await this.hits(e);if(e!==this.transport)return;let s=await e.toolArguments?.("catalog_export").catch(()=>[]);this.bySystem=!!s?.includes("system_sid");let o=wn(t,this.bySystem,n);await this.preselect(e,o),this.scopes=o}catch(t){e===this.transport&&(this.error=t instanceof Error?t.message:String(t))}}async preselect(e,t){if(this.entityId)try{let n=await e.getEntity(this.entityId),s=n?.domain==="BW"?"infoarea":"package",o=n&&t.find(l=>l.name===n.packageOrInfoarea&&l.kind===s);o&&(this.selected=o.key)}catch{}}async download(e){let t=this.transport;if(!(!t||this.saving)){this.saving=!0,this.outcome=void 0;try{let n=this.format,s=await t.toolArguments?.("catalog_export").catch(()=>[]),o=n!=="mermaid"&&!!s?.includes("limit")&&s.includes("offset"),l=await _n($=>t.callTool("catalog_export",$),{...e.kind!=="all"&&{scope:{[e.kind]:e.name}},...this.bySystem&&e.kind!=="all"&&e.sid&&{system_sid:e.sid},format:n,include_curation:this.curation,max_chars:0},o,($,N)=>this.progress=` ${$} of ${N}`),d=l.count,h=e.kind==="all"?"catalog":`catalog-${e.name}`,b=l.filename??`${h}.${n}`,g=l.text,f=b;t.saveFile?f=await t.saveFile(b,g):Do(b,g,l.mimeType??"text/plain");let w=d===void 0?"":` with ${d} ${d===1?"object":"objects"}`;this.outcome=f===null?{ok:!0,text:"Not saved"}:{ok:!0,text:`Saved ${f}${w}`}}catch(n){let s=n instanceof Error?n.message:String(n);this.outcome={ok:!1,text:/unknown tool|tool not found/i.test(s)?"This server cannot export the catalog itself; update erpl-adt, or use the command below.":`Export failed: ${s}`}}finally{this.saving=!1,this.progress=""}}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,t){let n=new Set(e.flatMap(s=>s.sids)).size>1;return a`<section>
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
            <span class="meta">${Io[s.kind]}</span>
            <span class="meta">${s.domains.join(", ")}</span>
            <span class="meta">${s.count} ${s.count===1?"object":"objects"}${s.count>s.members?`, ${s.members} listed in it`:""}</span>
            ${n?a`<span class="meta mono">${s.sid||(s.sids.length>1?"all systems":"")}</span>`:c}
          </label>`)}
      </div>
    </section>`}renderFormats(){return a`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${xn.map(e=>a`<label class="tile">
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
          @change=${n=>this.curation=n.target.checked} />
        Include business context (definitions, owners, confidentiality)
      </label>
      <div class="go">
        <button type="button" class="download primary" ?disabled=${t||this.saving}
          @click=${()=>void this.download(e)}>${this.saving?`Exporting…${this.progress}`:"Download"}</button>
        ${this.outcome?a`<span role=${this.outcome.ok?"status":"alert"} class=${this.outcome.ok?"muted":"warn"}>
              ${this.outcome.text}</span>`:c}
      </div>
      ${t?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:c}
    </section>`}renderCommand(e){if(this.format==="csv"||e.kind==="all")return c;let t=e.sid||this.typedSid,n=kn(e,t,this.format);return a`<section>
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
        <code class="mono">${n}</code>
        <button type="button" class="primary" ?disabled=${!t} @click=${()=>this.copy(n)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:c}
      <p class="note meta">
        This reads the system again and leaves out what was added here. Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let e=this.scopes,t=e?.find(n=>n.key===this.selected)??e?.[0];return a`
      <erpl-page-header title="Export" subtitle="Download what the catalog holds"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${e&&t?[this.renderScopes(e,t),this.renderFormats(),this.renderDownload(t),this.renderCommand(t)]:c}
      ${e&&!t?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:c}
      ${this.transport&&!e&&!this.error?a`<p class="meta">Loading…</p>`:c}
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
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],F.prototype,"transport",2),p([y({attribute:"entity-id"})],F.prototype,"entityId",2),p([v()],F.prototype,"curation",2),p([v()],F.prototype,"saving",2),p([v()],F.prototype,"progress",2),p([v()],F.prototype,"outcome",2),p([v()],F.prototype,"scopes",2),p([v()],F.prototype,"error",2),p([v()],F.prototype,"selected",2),p([v()],F.prototype,"format",2),p([v()],F.prototype,"typedSid",2),p([v()],F.prototype,"copied",2),F=p([C("erpl-feed-export")],F);var Lo="(prefers-color-scheme: dark)",Tn=["row","column","free","key_figure","characteristic","time_characteristic","unit","navigation_attribute"],jo={row:"Rows",column:"Columns",free:"Free characteristics",key_figure:"Key figures",characteristic:"Characteristics",time_characteristic:"Time characteristics",unit:"Units",navigation_attribute:"Navigation attributes"},Bo=[{value:"both",label:"Both ways"},{value:"up",label:"Where it comes from"},{value:"down",label:"Where it goes"}],Jt=r=>ne(r.technicalName,r.displayName).title,W=class extends _{constructor(){super(...arguments);this.entityId="";this.field="";this.direction="both";this.failure="";this.typed="";this.request=0;this.entityRequest=0;this.onScheme=()=>void this.load()}connectedCallback(){super.connectedCallback(),this.scheme=window.matchMedia?.(Lo),this.scheme?.addEventListener("change",this.onScheme)}disconnectedCallback(){this.scheme?.removeEventListener("change",this.onScheme),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.loadEntity(),["entityId","field","direction","transport"].some(t=>e.has(t))&&(this.picture=void 0,this.failure="",this.load())}async loadEntity(){let e=++this.entityRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let t=await this.transport.getEntity(this.entityId);e===this.entityRequest&&(this.entity=t)}catch{e===this.entityRequest&&(this.entity=null)}}async load(){let e=++this.request,{transport:t,entityId:n,field:s,direction:o}=this;if(!(!t||!n||!s))try{let l=await t.fieldLineageDiagram(n,s,{direction:o,variant:kr()});if(e!==this.request)return;let d=l.renderer!=="none"&&l.svg?Lt(l.svg):null;this.picture={diagram:l,svg:d?this.prepare(d,l):null}}catch(l){e===this.request&&(this.failure=H(l))}}prepare(e,t){let n=Number.parseFloat(e.getAttribute("width")??"")||0;e.removeAttribute("height"),e.setAttribute("width","100%"),n&&(e.style.maxWidth=`${n}px`),e.setAttribute("role","group"),e.setAttribute("aria-label",e.getAttribute("data-summary")??"Field lineage diagram");let s=new Map(t.nodes.map(o=>[o.id,o]));for(let o of e.querySelectorAll("rect[data-node]")){let l=s.get(o.getAttribute("data-node"));l&&(o.setAttribute("tabindex","0"),o.setAttribute("role","link"),o.setAttribute("aria-label",`${l.field} in ${Jt(l)}, ${l.subtype||l.objectType}. Open the object`))}for(let o of e.querySelectorAll("polyline.dp-edge"))o.setAttribute("aria-hidden","true");return e}choose(e){let t=e.trim();t&&(this.field=t,B(this,{name:"relate",id:this.entityId,lens:"fields",field:t}))}openNode(e){let t=e.target.closest("rect[data-node]")?.getAttribute("data-node"),n=this.picture?.diagram.nodes.find(s=>s.id===t);n&&(e.preventDefault(),B(this,{name:"entity",id:n.entityId}))}onCanvasKey(e){(e.key==="Enter"||e.key===" ")&&this.openNode(e)}renderPicker(){let e=this.entity?.fields??[],t=new Map;for(let o of e){let l=o.role??"";t.has(l)||t.set(l,[]),t.get(l).includes(o.name)||t.get(l).push(o.name)}let n=[...t.keys()].sort((o,l)=>{let d=Tn.indexOf(o),h=Tn.indexOf(l);return(d<0?99:d)-(h<0?99:h)}),s=e.some(o=>o.name===this.field);return a`<div class="pick">
      ${e.length?a`<label>Field
            <select aria-label="Field to trace" @change=${o=>this.choose(o.target.value)}>
              <option value="" ?selected=${!this.field} disabled>Pick a field…</option>
              ${!s&&this.field?a`<option selected value=${this.field}>${this.field}</option>`:c}
              ${n.map(o=>a`<optgroup label=${jo[o]??(o?X(o):"Fields")}>
                ${t.get(o).map(l=>a`<option value=${l} ?selected=${l===this.field}>${l}</option>`)}
              </optgroup>`)}
            </select></label>`:a`<form @submit=${o=>{o.preventDefault(),this.choose(this.typed)}}><label>Field <input aria-label="Field to trace" placeholder="Field name" .value=${this.typed||this.field}
            @input=${o=>this.typed=o.target.value} /></label>
            <button type="submit">Trace</button></form>`}
      <div class="ways" role="group" aria-label="Direction">
        ${Bo.map(o=>a`<button type="button" aria-pressed=${String(o.value===this.direction)}
          @click=${()=>this.direction=o.value}>${o.label}</button>`)}
      </div>
    </div>`}link(e,t){return a`<a href=${M(e)} @click=${n=>I(this,n,e)}>${t}</a>`}rule(e){let t=Ft[e.rule];return a`<div class=${e.changes?"changes":""}>${t?a`<span class="sign" aria-hidden="true">${t}</span>`:c}${zt(e.rule)}${e.changes?a`<span class="meta"> · changes the value</span>`:c}</div>
      ${e.formula?a`<div class="mono">${e.formula}</div>`:c}
      ${e.constant!==null?a`<div>Constant <span class="mono">${e.constant||"(empty)"}</span></div>`:c}`}renderTable(e){let t=new Map(e.nodes.map(o=>[o.id,o])),n=[...e.nodes].sort((o,l)=>o.depth-l.depth||o.technicalName.localeCompare(l.technicalName)),s=o=>o===0?"Start":o<0?`${-o} up`:`${o} down`;return a`<table aria-label="Hops of ${e.field}">
      <thead><tr><th scope="col">Step</th><th scope="col">Object</th><th scope="col">Field</th>
        <th scope="col">Comes from</th><th scope="col">Rule</th></tr></thead>
      <tbody>${n.map(o=>{let l=e.edges.filter(b=>b.toId===o.id),d=e.constants.filter(b=>b.toId===o.id),h=o.depth===0;return a`<tr class=${h?"start":""}>
          <td>${s(o.depth)}</td>
          <td>${this.link({name:"entity",id:o.entityId},Jt(o))} <span class="type">${o.subtype||o.objectType}</span></td>
          <td>${h?a`<span class="mono">${o.field}</span>`:a`<button class="link" title="Trace ${o.field} in ${Jt(o)}"
                @click=${()=>B(this,{name:"relate",id:o.entityId,lens:"fields",field:o.field})}>${o.field}</button>`}</td>
          <td>${d.map(b=>a`<div>Constant <span class="mono">${b.constant||"(empty)"}</span></div>`)}${l.length?l.map(b=>{let g=t.get(b.fromId);return a`<div><span class="mono">${g?.field??b.fromId}</span>${g?a` <span class="type">in ${Jt(g)}</span>`:c}</div>`}):d.length?c:a`<span class="meta">${o.depth<0||h&&this.direction!=="down"?"origin: no mapping leads further":"—"}</span>`}</td>
          <td>${d.length?a`<div class="changes"><span class="sign" aria-hidden="true">1</span>Constant</div>`:c}${l.map(b=>this.rule(b))}</td>
        </tr>`})}</tbody>
    </table>`}renderTrace(){if(this.failure)return a`<p class="error" role="alert">Could not trace this field: ${this.failure}</p>`;if(!this.field)return a`<p class="note">Pick a field to see where its value comes from and where it goes.</p>`;let e=this.picture;if(!e)return a`<p class="meta">Loading…</p>`;let{diagram:t,svg:n}=e;return a`
      ${n?a`<div class="canvas" @click=${this.openNode} @keydown=${this.onCanvasKey}>${n}</div>
          <div class="legend" aria-label="Key">
            <span><span class="thin"></span> passed on</span><span><span class="thick"></span> value changed</span>
            <span><span class="sign">=</span>copied</span><span><span class="sign">N</span>renamed</span>
            <span><span class="sign">ƒ</span>formula</span><span><span class="sign">1</span>constant</span>
            <span>Select a box to open its object</span>
          </div>`:a`<p class="meta note">No picture: ${t.reason??"the server sent none"}. The hops are listed below.</p>`}
      ${t.note?a`<p class="note">${t.note}</p>`:c}
      ${t.truncated?a`<p class="note">The way goes on beyond what is shown.</p>`:c}
      ${this.renderTable(t)}`}render(){return this.entityId?a`${this.renderPicker()}${this.renderTrace()}`:c}};W.styles=[S,T`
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
    `],p([y({attribute:"entity-id"})],W.prototype,"entityId",2),p([y()],W.prototype,"field",2),p([y()],W.prototype,"direction",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],W.prototype,"transport",2),p([v()],W.prototype,"entity",2),p([v()],W.prototype,"picture",2),p([v()],W.prototype,"failure",2),p([v()],W.prototype,"typed",2),W=p([C("erpl-field-lineage")],W);var Ze=(r,i,e=!1)=>i?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${r}</span>`:a`<span class=${e?"mono":""}>${r}</span>`,Cr=r=>({rows:je(r),last:_r,lastHeader:"Relationship"});function Kt(r,i,e){let t=new Map;for(let n of r){let s=i==="from"?n.fromId:n.toId;t.set(s,Math.min(t.get(s)??1/0,n.depth??0))}return je(r.map(n=>({edge:n,side:i}))).map(n=>({row:n,hops:e(t.get(n.id))}))}function Sr(r){let i=new Map(r.map(({row:e,hops:t})=>[e,t]));return{rows:[...i.keys()],last:e=>i.get(e),lastHeader:"Hops"}}var Cn=r=>Sr(Kt(r,"from",String)),Sn=r=>Sr(Kt(r,"to",String)),An=(r,i)=>Sr([...Kt(r,"from",e=>`${e} up`),...Kt(i,"to",e=>`${e} down`)]);function Rn(r,i,e,t){let n=e?r.rows.filter(s=>Vt(s,i,e)):r.rows;return{header:["Name","Type","Description",r.lastHeader],columns:[3,1,4,2],rows:ut(n,i).map(s=>{let o=s.name===null?"Not in the catalog":$e(s)===s.name?s.title??"":s.name;return{id:`${s.side} ${s.id}`,cells:[Ze($e(s),s.unsure,s.name!==null),Ze(a`<erpl-type-badge code=${Le(s,i)}></erpl-type-badge>`,s.unsure),Ze(o,s.unsure),Ze(r.last(s),s.unsure)],...s.name===null?{}:{onClick:()=>t(s.id)}}})}}function En(r){return{header:["Field","Formula"],columns:[1,3],rows:r.map(i=>({id:i.name,cells:[Ze(i.name,!1,!0),Ze(i.formula,!1,!0)]}))}}var Fo=8,Ar={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},upstream:{label:"Upstream",empty:"Nothing upstream of this entity"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},lineage:{label:"Lineage",empty:"No data flow is recorded for this entity"},fields:{label:"Field lineage",empty:""},drivers:{label:"Drivers",empty:"No calculated fields"}},mt=r=>r.out!==null||r.in!==null,zo={graph:"Graph",table:"Table"},j=class extends _{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.view="";this.direction="both";this.field="";this.depth=5;this.failure="";this.moreFailure="";this.loadingMore=!1;this.subtypes=new Map;this.needle="";this.users="";this.headerRequest=0;this.request=0}get current(){return ge.includes(this.lens)?this.lens:"used-by"}get isFlow(){return this.current==="upstream"||this.current==="downstream"||this.current==="lineage"}get shownAs(){return this.view==="table"?"table":"graph"}willUpdate(e){let t=e.has("entityId")||e.has("transport");t&&this.loadEntity(),(t||["lens","direction","depth"].some(n=>e.has(n)))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let t=await this.transport.getEntity(this.entityId);if(e!==this.headerRequest)return;this.entity=t,t&&Me(this,ve,{title:t.technicalName})}catch{}}async fetch(e,t){let n=this.entityId;switch(t){case"used-by":case"depends-on":return{lens:t,...await this.page(e,t)};case"upstream":return{lens:t,lineage:await e.lineage(n,{maxDepth:this.depth,direction:"up"})};case"downstream":return{lens:t,lineage:await e.lineage(n,{maxDepth:this.depth})};case"lineage":{let s=d=>this.direction==="both"||this.direction===d?e.lineage(n,{maxDepth:this.depth,...d==="up"&&{direction:d}}):Promise.resolve(null),[o,l]=await Promise.all([s("up"),s("down")]);return{lens:t,up:o,down:l}}case"drivers":return{lens:t,fields:await e.driverTree(n)};case"fields":return{lens:t}}}async page(e,t,n){let s=this.entityId,o={edges:[],hasMore:!1,nextCursor:null},l=(b,g)=>g===null?Promise.resolve(o):b(g),d=n,h=[];do{let[b,g]=await Promise.all([l(f=>e.edgesFrom(s,f===void 0?{}:{cursor:f}),d?.out),l(f=>e.edgesTo(s,f===void 0?{}:{cursor:f}),d?.in)]);d={out:b.nextCursor,in:g.nextCursor},h=It(t,b.edges,g.edges)}while(!h.length&&mt(d));return{neighbors:h,next:d}}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,this.needle="",this.users="",!(!this.transport||!this.entityId))try{let t=await this.fetch(this.transport,this.current);if(e!==this.request)return;this.data=t,this.complete(this.transport,t,e)}catch(t){e===this.request&&(this.failure=H(t))}}listed(e){switch(e.lens){case"used-by":case"depends-on":return Cr(e.neighbors);case"upstream":return Cn(e.lineage.chain);case"downstream":return Sn(e.lineage.chain);case"lineage":return An(e.up?.chain??[],e.down?.chain??[]);case"drivers":case"fields":return null}}async complete(e,t,n){let s=await Ht(e,this.listed(t)?.rows??[]);if(n===this.request&&s.size&&(this.subtypes=new Map([...this.subtypes,...s])),!(t.lens!=="downstream"||t.lineage.chain.length))try{let{neighbors:o,next:l}=await this.page(e,"used-by");n===this.request&&(this.users=`${Cr(o).rows.length}${mt(l)?"+":""}`)}catch{}}async loadMore(){let e=this.data;if(!this.transport||!e||!("neighbors"in e)||!mt(e.next)||this.loadingMore)return;let t=this.request;this.loadingMore=!0,this.moreFailure="";try{let n=await this.page(this.transport,e.lens,e.next);if(t!==this.request)return;this.data={lens:e.lens,neighbors:[...e.neighbors,...n.neighbors],next:n.next},this.complete(this.transport,this.data,t)}catch(n){t===this.request&&(this.moreFailure=H(n))}t===this.request&&(this.loadingMore=!1)}show(e,t=this.view){this.lens=e,this.view=t,B(this,{name:"relate",id:this.entityId,lens:e,...t&&{view:t}})}async onViewKey(e){e.key!=="ArrowRight"&&e.key!=="ArrowLeft"||(e.preventDefault(),e.stopPropagation(),this.show(this.current,this.shownAs==="graph"?"table":"graph"),await this.updateComplete,this.renderRoot.querySelector('.views [aria-selected="true"]')?.focus())}async onTabKey(e){let t=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!t)return;e.preventDefault();let n=ge[(ge.indexOf(this.current)+t+ge.length)%ge.length];this.show(n),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return c;let t={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${M(t)} @click=${n=>I(this,n,t)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){if(e.lens==="drivers")return En(e.fields);if(e.lens==="fields")return{header:[],columns:[],rows:[]};let t=n=>B(this,{name:"entity",id:n});return Rn(this.listed(e),this.subtypes,this.needle,t)}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:c;let t=this.table(e),s=this.listed(e)?.rows.length??0,o="neighbors"in e&&mt(e.next);return a`
      ${s>Fo?a`<input type="search" aria-label="Filter the list" placeholder="Filter ${o?`the ${s} loaded`:s} by name or type"
            .value=${this.needle} @input=${l=>this.needle=l.target.value} />`:c}
      ${Nt(e.lens,a`<erpl-divided-table .header=${t.header} .columns=${t.columns} .rows=${t.rows}
          empty-text=${this.needle?o?`No match in the ${s} loaded`:"No match":Ar[e.lens].empty}></erpl-divided-table>`)}
      ${this.users?a`<p class="after">No data flows on from here.
            <button type="button" class="link" @click=${()=>this.show("used-by")}>See Used by (${this.users})</button></p>`:c}
      ${(e.lens==="upstream"||e.lens==="downstream")&&e.lineage.truncated||e.lens==="lineage"&&(e.up?.truncated||e.down?.truncated)?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:c}
      ${"neighbors"in e&&mt(e.next)?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:c}
          </div>`:c}
    `}renderViews(){return this.isFlow?a`<div class="views" role="tablist" aria-label="View" @keydown=${this.onViewKey}>
      ${dr.map(e=>a`<button role="tab" aria-selected=${String(e===this.shownAs)}
          tabindex=${e===this.shownAs?"0":"-1"} @click=${()=>this.show(this.current,e)}>
          ${zo[e]}</button>`)}
    </div>`:c}renderPanel(){return this.current==="fields"?a`<erpl-field-lineage entity-id=${this.entityId} field=${this.field} .transport=${this.transport}></erpl-field-lineage>`:!this.isFlow||this.shownAs==="table"?this.renderLens():a`<erpl-lineage-graph resizable entity-id=${this.entityId} depth=${this.depth}
      direction=${this.current==="downstream"?"down":this.current==="upstream"?"up":this.direction} .transport=${this.transport}>
      <div slot="fallback">${this.renderLens()}</div>
    </erpl-lineage-graph>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar">
        <div role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
          ${ge.map(t=>a`<button role="tab" aria-selected=${String(t===e)}
              tabindex=${t===e?"0":"-1"} @click=${()=>this.show(t)}>${Ar[t].label}</button>`)}
        </div>
        ${this.renderViews()}
      </div>
      <div role="tabpanel" aria-label=${Ar[e].label}>${this.renderPanel()}</div>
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
    `],p([y({attribute:"entity-id"})],j.prototype,"entityId",2),p([y()],j.prototype,"lens",2),p([y()],j.prototype,"view",2),p([y()],j.prototype,"direction",2),p([y()],j.prototype,"field",2),p([y({type:Number})],j.prototype,"depth",2),p([O({context:E,subscribe:!0}),y({attribute:!1})],j.prototype,"transport",2),p([v()],j.prototype,"entity",2),p([v()],j.prototype,"data",2),p([v()],j.prototype,"failure",2),p([v()],j.prototype,"moreFailure",2),p([v()],j.prototype,"loadingMore",2),p([v()],j.prototype,"subtypes",2),p([v()],j.prototype,"needle",2),p([v()],j.prototype,"users",2),j=p([C("erpl-relationships")],j);function qo(r){let i=Ne(r);return i?`${St(i,new Date)} ${lt(r)}`:r}function On(r,i){if(r==="ok"||r==="")return c;let e=r.charAt(0).toUpperCase()+r.slice(1);return a`<erpl-pill slot=${i??c} kind="warning">${e}</erpl-pill>`}var Nn=r=>r.finishedAt||r.startedAt,_e=class extends _{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[t,n]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:t,runs:n})}catch(t){e===this.transport&&(this.error=t instanceof Error?t.message:String(t))}}renderStrip(e){let t=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${t.map(([n,s,o])=>a`<div class="stat">
          <div class="caps">${n.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${s}</div>
        </div>`)}
    </div>`}warningCount({warnings:e,warningCount:t}){return t?a`<span style="color:var(--warning-ink);font-weight:600">${t}
      ${t===1?"warning":"warnings"}</span>`:c}notes({warnings:e,warningCount:t,incompleteScopes:n}){let s=t-e.length;if(!(!e.length&&!n.length))return a`${e.map(o=>a`<div>${o.count>1?`${o.count} × `:""}${o.message}</div>`)}
    ${s>0?a`<div>${s} more not listed</div>`:c}
    ${n.length?a`<div>Not read completely: ${n.map(ke).join(" · ")}</div>`:c}`}renderRuns(e){let t=e.map(n=>({id:n.id,detail:this.notes(n),cells:[a`<span class="mono">${ce(Nn(n))}</span>`,a`<span title=${n.scope}>${ke(n.scope)}</span>`,a`<span class="muted">${n.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${Yr(n)}</span>${On(n.status)}${this.warningCount(n)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[3,3,2,4]}
        .rows=${t}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${qo(Nn(e))} · ${ke(e.scope)}`:""}>
        ${e?On(e.status,"pill"):c}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:c}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:c}
    `}};_e.styles=[S,G,T`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([O({context:E,subscribe:!0}),y({attribute:!1})],_e.prototype,"transport",2),p([v()],_e.prototype,"data",2),p([v()],_e.prototype,"error",2),_e=p([C("erpl-sync-status")],_e);var ae=class extends _{constructor(){super();this.route={name:"discover"};this.sidebar=new pe({name:"width.sidebar",initial:220,min:160,max:()=>Math.min(400,(this.clientWidth||window.innerWidth)-600)});new xe(this,[this.sidebar]),this.addEventListener(cr,e=>{e.stopPropagation();let{route:t}=e.detail;this.leaves(t)?this.ask({proceed:()=>this.go(t)}):this.router?.navigate(t)}),this.addEventListener(ve,e=>this.name(e.detail.title))}unsaved(){return!!this.renderRoot?.querySelector("erpl-curate")?.dirty}leaves(e){return!(e.name==="curate"&&this.route.name==="curate"&&e.id===this.route.id)&&this.unsaved()}confirmLeave(){return this.unsaved()?new Promise(e=>this.ask({proceed:()=>e(!0),keep:()=>e(!1)})):Promise.resolve(!0)}ask(e){if(this.question?.keep?.(),!this.question){let t=document.activeElement;for(;t?.shadowRoot?.activeElement;)t=t.shadowRoot.activeElement;this.returnFocus=t}this.question=e}answer(e){let t=this.question;this.question=void 0,e?t?.proceed():t?.keep?.()}go(e){this.route=e,this.router?.navigate(e)}name(e){document.title=e?`${e} · erpl-adt catalog`:"erpl-adt catalog"}show(e){this.route=e,e.name==="sync"?this.name("Sync status"):e.name==="feed"?this.name("Export"):e.name==="discover"&&this.name(e.domain??"")}connectedCallback(){super.connectedCallback(),this.router=new Tt,this.route=this.router.route,this.router.guard((e,t)=>this.leaves(e)?(this.ask({proceed:t}),!0):!1),this.router.subscribe(e=>this.show(e)),this.show(this.route)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}updated(){this.style.setProperty("--sidebar-width",`${this.sidebar.size}px`);let e=this.renderRoot.querySelector("dialog");e&&!e.open?(e.showModal(),e.querySelector(".keep").focus()):!e&&this.returnFocus&&(this.returnFocus.isConnected&&this.returnFocus.focus(),this.returnFocus=void 0)}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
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
    `],p([ar({context:E}),y({attribute:!1})],ae.prototype,"transport",2),p([v()],ae.prototype,"route",2),p([v()],ae.prototype,"question",2),ae=p([C("erpl-app-shell")],ae);var q=class extends Error{constructor(e,t,n){super(t);this.kind=e;this.name="CatalogError";this.code=n}};function Mn(r){let{code:i,message:e}=r??{};return new q("rpc",typeof e=="string"?e:"Unknown MCP error",typeof i=="number"?i:void 0)}function Pn(r){if(r instanceof q)return r;let i=r instanceof Error?r.message:String(r);return new q("transport",i)}var Uo=r=>Object.fromEntries(Object.entries(r).filter(([,i])=>i!==void 0));function Vo(r){let i=Array.isArray(r.content)?r.content[0]:void 0,e=P(i)&&typeof i.text=="string"?i.text:"The tool failed";try{let t=JSON.parse(e),n=P(t)&&P(t.error)?t.error:t;if(P(n)&&typeof n.message=="string")return new q("tool",n.message)}catch{}return new q("tool",e)}function Ho(r){if(!P(r))throw new q("protocol","Empty response from the MCP server");if(r.isError===!0)throw Vo(r);if(P(r.structuredContent))return r.structuredContent;let i=Array.isArray(r.content)?r.content[0]:void 0;if(P(i)&&typeof i.text=="string"){try{let e=JSON.parse(i.text);if(P(e))return e}catch{}throw new q("protocol","The tool returned no JSON object")}throw new q("protocol","The tool returned no content")}var Wt=class{constructor(){this.revision=0;this.invalidated=new Set}onInvalidate(i){return this.invalidated.add(i),()=>this.invalidated.delete(i)}invalidate(){this.revision+=1;for(let i of[...this.invalidated])i()}async toolArguments(i){let e=await this.rpc?.("tools/list",{}),t=x(P(e)?e.tools:void 0).find(n=>n.name===i);return Object.keys(k(k(t?.inputSchema)?.properties)??{})}async callTool(i,e={}){return Ho(await this.toolsCall(i,Uo(e)))}async search(i,e={}){return Wi(await this.callTool("catalog_search",{query:i,mode:e.mode,max_results:e.maxResults,cursor:e.cursor,domain:e.domain,object_type:e.objectType,subtype:e.objectSubtype,curated_only:e.curatedOnly}))}async getEntity(i){try{return jt(await this.callTool("catalog_get",{id:i,sections:["all"]}))}catch(e){if(e instanceof q&&e.message.startsWith("No entity with id"))return null;throw e}}async edgesTo(i,e={}){let t={id:i,direction:"in",max_results:e.maxResults,cursor:e.cursor};return xr(await this.callTool("catalog_edges",t))}async edgesFrom(i,e={}){return xr(await this.callTool("catalog_edges",{id:i,kinds:e.kinds?.length?e.kinds:void 0,max_results:e.maxResults,cursor:e.cursor}))}async lineage(i,e={}){let t={id:i,max_depth:e.maxDepth,direction:e.direction},n=await this.callTool("catalog_lineage",t),s=wr(n);for(;n.has_more===!0;)n=await this.callTool("catalog_lineage",{...t,cursor:n.next_cursor}),s.chain.push(...wr(n).chain);return s}async lineageDiagram(i,e={}){let{direction:t,maxDepth:n,variant:s}=e,o={id:i,direction:t,max_depth:n,variant:s,include_svg:!0};return rn(await this.callTool("catalog_lineage_diagram",o))}async lineageEdge(i,e){return sn(await this.callTool("catalog_lineage_edge",{from_id:i,to_id:e}))}async fieldLineageDiagram(i,e,t={}){let{direction:n,maxDepth:s,variant:o}=t,l={id:i,field:e,direction:n,max_depth:s,variant:o};return on(await this.callTool("catalog_field_lineage_diagram",l))}async driverTree(i){return Yi(await this.callTool("catalog_driver_tree",{id:i}))}async syncStatus(i={}){let e={max_results:i.maxResults};return Qi(await this.callTool("catalog_sync_status",e))}async stats(){let i=Xi(await this.callTool("catalog_stats")),e=this.syncedAt!==void 0&&i.cacheSyncedAt!==this.syncedAt;return this.syncedAt=i.cacheSyncedAt,e&&this.invalidate(),i}async objectTypes(i){let e={query:i||void 0};return en(await this.callTool("catalog_object_types",e))}async objectSubtypes(i){let e={query:i||void 0};return tn(await this.callTool("catalog_object_subtypes",e))}async annotate(i,e){let{definition:t,owner:n,lob:s,confidentiality:o}=e;await this.callTool("catalog_annotate",{id:i,definition:t,owner:n,lob:s,confidentiality:o}),this.invalidate()}};var In="erpl-adt.token",Gt=class{constructor(i=window){this.page=i;this.memory="";this.takeFromAddress()}get(){this.takeFromAddress();try{return this.page.sessionStorage.getItem(In)??this.memory}catch{return this.memory}}ask(i){let e=this.get();return e&&e!==i?Promise.resolve(e):(this.asking??=this.prompt(i!=="").finally(()=>{this.asking=void 0}),this.asking)}keep(i){this.memory=i;try{this.page.sessionStorage.setItem(In,i)}catch{}}takeFromAddress(){let{pathname:i,search:e,hash:t}=this.page.location,n=t.replace(/^#/,"").split("&"),s=n.find(d=>d.startsWith("token="));if(s===void 0)return;let o=n.filter(d=>!d.startsWith("token=")).join("&");this.page.history.replaceState(this.page.history.state,"",`${i}${e}${o?`#${o}`:""}`);let l=s.slice(6);try{l=decodeURIComponent(l)}catch{}l&&this.keep(l)}prompt(i){let e=this.page.document,t=e.createElement("dialog");t.setAttribute("data-erpl-token",""),t.setAttribute("aria-label","Access token");let n=e.createElement("form"),s=e.createElement("p");s.textContent=i?"That access token was not accepted. Enter the one the server was started with.":"This catalog needs an access token. Enter the one the server was started with.";let o=e.createElement("input");o.type="password",o.required=!0,o.autocomplete="off",o.setAttribute("aria-label","Access token");let l=e.createElement("button");return l.type="submit",l.textContent="Open catalog",n.append(s,o,l),t.append(n),e.body.append(t),new Promise(d=>{let h=!1,b=g=>{h||(h=!0,t.remove(),g&&this.keep(g),d(g))};n.addEventListener("submit",g=>{g.preventDefault();let f=o.value.trim();f&&b(f)}),t.addEventListener("cancel",()=>b(null)),t.addEventListener("close",()=>b(null)),typeof t.showModal=="function"?t.showModal():t.setAttribute("open",""),o.focus()})}};var Jo=3e5,Ko=9e4,Yt=class extends Wt{constructor(e={}){super();this.nextId=1;this.url=`${(e.baseUrl??"").replace(/\/+$/,"")}/mcp`,this.fetch=e.fetch??((t,n)=>fetch(t,n)),this.timeoutMs=e.timeoutMs??3e4,this.tokens=e.tokens??(!e.baseUrl&&!e.fetch&&typeof window<"u"?new Gt:void 0)}async post(e,t,n,s){try{let o=await this.fetch(this.url,{method:"POST",headers:{"Content-Type":"application/json",...s?{Authorization:`Bearer ${s}`}:{}},body:JSON.stringify({jsonrpc:"2.0",id:this.nextId++,method:e,params:t}),signal:AbortSignal.timeout(n)});return{response:o,body:await o.text()}}catch(o){throw Pn(o)}}toolsCall(e,t){let n=e==="catalog_export"?Jo:e==="adt_data_preview"?Ko:0,s=Math.max(this.timeoutMs,n);return this.send("tools/call",{name:e,arguments:t},s)}rpc(e,t){return this.send(e,t,this.timeoutMs)}async send(e,t,n){let s=this.tokens?.get()??"",{response:o,body:l}=await this.post(e,t,n,s);for(;o.status===401&&this.tokens;){let h=await this.tokens.ask(s);if(h===null)break;s=h,{response:o,body:l}=await this.post(e,t,n,s)}if(o.status===401&&this.tokens)throw new q("transport","The catalog server needs an access token");let d;try{d=JSON.parse(l)}catch{}if(d?.error)throw Mn(d.error);if(!o.ok)throw new q("transport",`The catalog server answered HTTP ${o.status}`);if(!d)throw new q("protocol","The catalog server did not answer with JSON");return d.result}};var Dn=document.querySelector("erpl-app-shell");Dn instanceof ae&&(Dn.transport=new Yt);
