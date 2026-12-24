var kr=Object.defineProperty;var Cr=Object.getOwnPropertyDescriptor;var p=(t,n,e,r)=>{for(var i=r>1?void 0:r?Cr(n,e):n,s=t.length-1,o;s>=0;s--)(o=t[s])&&(i=(r?o(n,e,i):o(i))||i);return r&&i&&kr(n,e,i),i};var Me=globalThis,Ue=Me.ShadowRoot&&(Me.ShadyCSS===void 0||Me.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,ct=Symbol(),Lt=new WeakMap,Oe=class{constructor(n,e,r){if(this._$cssResult$=!0,r!==ct)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=n,this.t=e}get styleSheet(){let n=this.o,e=this.t;if(Ue&&n===void 0){let r=e!==void 0&&e.length===1;r&&(n=Lt.get(e)),n===void 0&&((this.o=n=new CSSStyleSheet).replaceSync(this.cssText),r&&Lt.set(e,n))}return n}toString(){return this.cssText}},Mt=t=>new Oe(typeof t=="string"?t:t+"",void 0,ct),$=(t,...n)=>{let e=t.length===1?t[0]:n.reduce((r,i,s)=>r+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(i)+t[s+1],t[0]);return new Oe(e,t,ct)},Ut=(t,n)=>{if(Ue)t.adoptedStyleSheets=n.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of n){let r=document.createElement("style"),i=Me.litNonce;i!==void 0&&r.setAttribute("nonce",i),r.textContent=e.cssText,t.appendChild(r)}},dt=Ue?t=>t:t=>t instanceof CSSStyleSheet?(n=>{let e="";for(let r of n.cssRules)e+=r.cssText;return Mt(e)})(t):t;var{is:Tr,defineProperty:Rr,getOwnPropertyDescriptor:Sr,getOwnPropertyNames:Ar,getOwnPropertySymbols:Or,getPrototypeOf:Er}=Object,Fe=globalThis,Ft=Fe.trustedTypes,Nr=Ft?Ft.emptyScript:"",Dr=Fe.reactiveElementPolyfillSupport,Ee=(t,n)=>t,Ne={toAttribute(t,n){switch(n){case Boolean:t=t?Nr:null;break;case Object:case Array:t=t==null?t:JSON.stringify(t)}return t},fromAttribute(t,n){let e=t;switch(n){case Boolean:e=t!==null;break;case Number:e=t===null?null:Number(t);break;case Object:case Array:try{e=JSON.parse(t)}catch{e=null}}return e}},qe=(t,n)=>!Tr(t,n),qt={attribute:!0,type:String,converter:Ne,reflect:!1,useDefault:!1,hasChanged:qe};Symbol.metadata??=Symbol("metadata"),Fe.litPropertyMetadata??=new WeakMap;var Y=class extends HTMLElement{static addInitializer(n){this._$Ei(),(this.l??=[]).push(n)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(n,e=qt){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(n)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(n,e),!e.noAccessor){let r=Symbol(),i=this.getPropertyDescriptor(n,r,e);i!==void 0&&Rr(this.prototype,n,i)}}static getPropertyDescriptor(n,e,r){let{get:i,set:s}=Sr(this.prototype,n)??{get(){return this[e]},set(o){this[e]=o}};return{get:i,set(o){let l=i?.call(this);s?.call(this,o),this.requestUpdate(n,l,r)},configurable:!0,enumerable:!0}}static getPropertyOptions(n){return this.elementProperties.get(n)??qt}static _$Ei(){if(this.hasOwnProperty(Ee("elementProperties")))return;let n=Er(this);n.finalize(),n.l!==void 0&&(this.l=[...n.l]),this.elementProperties=new Map(n.elementProperties)}static finalize(){if(this.hasOwnProperty(Ee("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(Ee("properties"))){let e=this.properties,r=[...Ar(e),...Or(e)];for(let i of r)this.createProperty(i,e[i])}let n=this[Symbol.metadata];if(n!==null){let e=litPropertyMetadata.get(n);if(e!==void 0)for(let[r,i]of e)this.elementProperties.set(r,i)}this._$Eh=new Map;for(let[e,r]of this.elementProperties){let i=this._$Eu(e,r);i!==void 0&&this._$Eh.set(i,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(n){let e=[];if(Array.isArray(n)){let r=new Set(n.flat(1/0).reverse());for(let i of r)e.unshift(dt(i))}else n!==void 0&&e.push(dt(n));return e}static _$Eu(n,e){let r=e.attribute;return r===!1?void 0:typeof r=="string"?r:typeof n=="string"?n.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(n=>this.enableUpdating=n),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(n=>n(this))}addController(n){(this._$EO??=new Set).add(n),this.renderRoot!==void 0&&this.isConnected&&n.hostConnected?.()}removeController(n){this._$EO?.delete(n)}_$E_(){let n=new Map,e=this.constructor.elementProperties;for(let r of e.keys())this.hasOwnProperty(r)&&(n.set(r,this[r]),delete this[r]);n.size>0&&(this._$Ep=n)}createRenderRoot(){let n=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return Ut(n,this.constructor.elementStyles),n}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(n=>n.hostConnected?.())}enableUpdating(n){}disconnectedCallback(){this._$EO?.forEach(n=>n.hostDisconnected?.())}attributeChangedCallback(n,e,r){this._$AK(n,r)}_$ET(n,e){let r=this.constructor.elementProperties.get(n),i=this.constructor._$Eu(n,r);if(i!==void 0&&r.reflect===!0){let s=(r.converter?.toAttribute!==void 0?r.converter:Ne).toAttribute(e,r.type);this._$Em=n,s==null?this.removeAttribute(i):this.setAttribute(i,s),this._$Em=null}}_$AK(n,e){let r=this.constructor,i=r._$Eh.get(n);if(i!==void 0&&this._$Em!==i){let s=r.getPropertyOptions(i),o=typeof s.converter=="function"?{fromAttribute:s.converter}:s.converter?.fromAttribute!==void 0?s.converter:Ne;this._$Em=i;let l=o.fromAttribute(e,s.type);this[i]=l??this._$Ej?.get(i)??l,this._$Em=null}}requestUpdate(n,e,r,i=!1,s){if(n!==void 0){let o=this.constructor;if(i===!1&&(s=this[n]),r??=o.getPropertyOptions(n),!((r.hasChanged??qe)(s,e)||r.useDefault&&r.reflect&&s===this._$Ej?.get(n)&&!this.hasAttribute(o._$Eu(n,r))))return;this.C(n,e,r)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(n,e,{useDefault:r,reflect:i,wrapped:s},o){r&&!(this._$Ej??=new Map).has(n)&&(this._$Ej.set(n,o??e??this[n]),s!==!0||o!==void 0)||(this._$AL.has(n)||(this.hasUpdated||r||(e=void 0),this._$AL.set(n,e)),i===!0&&this._$Em!==n&&(this._$Eq??=new Set).add(n))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let n=this.scheduleUpdate();return n!=null&&await n,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[i,s]of this._$Ep)this[i]=s;this._$Ep=void 0}let r=this.constructor.elementProperties;if(r.size>0)for(let[i,s]of r){let{wrapped:o}=s,l=this[i];o!==!0||this._$AL.has(i)||l===void 0||this.C(i,void 0,s,l)}}let n=!1,e=this._$AL;try{n=this.shouldUpdate(e),n?(this.willUpdate(e),this._$EO?.forEach(r=>r.hostUpdate?.()),this.update(e)):this._$EM()}catch(r){throw n=!1,this._$EM(),r}n&&this._$AE(e)}willUpdate(n){}_$AE(n){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(n)),this.updated(n)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(n){return!0}update(n){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(n){}firstUpdated(n){}};Y.elementStyles=[],Y.shadowRootOptions={mode:"open"},Y[Ee("elementProperties")]=new Map,Y[Ee("finalized")]=new Map,Dr?.({ReactiveElement:Y}),(Fe.reactiveElementVersions??=[]).push("2.1.2");var ut=globalThis,Vt=t=>t,Ve=ut.trustedTypes,Ht=Ve?Ve.createPolicy("lit-html",{createHTML:t=>t}):void 0,mt="$lit$",X=`lit$${Math.random().toFixed(9).slice(2)}$`,ht="?"+X,Pr=`<${ht}>`,me=document,Pe=()=>me.createComment(""),je=t=>t===null||typeof t!="object"&&typeof t!="function",gt=Array.isArray,Qt=t=>gt(t)||typeof t?.[Symbol.iterator]=="function",pt=`[ 	
\f\r]`,De=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,zt=/-->/g,Kt=/>/g,pe=RegExp(`>|${pt}(?:([^\\s"'>=/]+)(${pt}*=${pt}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),Jt=/'/g,Wt=/"/g,Yt=/^(?:script|style|textarea|title)$/i,ft=t=>(n,...e)=>({_$litType$:t,strings:n,values:e}),a=ft(1),vt=ft(2),Gi=ft(3),L=Symbol.for("lit-noChange"),d=Symbol.for("lit-nothing"),Gt=new WeakMap,ue=me.createTreeWalker(me,129);function Xt(t,n){if(!gt(t)||!t.hasOwnProperty("raw"))throw Error("invalid template strings array");return Ht!==void 0?Ht.createHTML(n):n}var Zt=(t,n)=>{let e=t.length-1,r=[],i,s=n===2?"<svg>":n===3?"<math>":"",o=De;for(let l=0;l<e;l++){let c=t[l],m,x,f=-1,h=0;for(;h<c.length&&(o.lastIndex=h,x=o.exec(c),x!==null);)h=o.lastIndex,o===De?x[1]==="!--"?o=zt:x[1]!==void 0?o=Kt:x[2]!==void 0?(Yt.test(x[2])&&(i=RegExp("</"+x[2],"g")),o=pe):x[3]!==void 0&&(o=pe):o===pe?x[0]===">"?(o=i??De,f=-1):x[1]===void 0?f=-2:(f=o.lastIndex-x[2].length,m=x[1],o=x[3]===void 0?pe:x[3]==='"'?Wt:Jt):o===Wt||o===Jt?o=pe:o===zt||o===Kt?o=De:(o=pe,i=void 0);let y=o===pe&&t[l+1].startsWith("/>")?" ":"";s+=o===De?c+Pr:f>=0?(r.push(m),c.slice(0,f)+mt+c.slice(f)+X+y):c+X+(f===-2?l:y)}return[Xt(t,s+(t[e]||"<?>")+(n===2?"</svg>":n===3?"</math>":"")),r]},Be=class t{constructor({strings:n,_$litType$:e},r){let i;this.parts=[];let s=0,o=0,l=n.length-1,c=this.parts,[m,x]=Zt(n,e);if(this.el=t.createElement(m,r),ue.currentNode=this.el.content,e===2||e===3){let f=this.el.content.firstChild;f.replaceWith(...f.childNodes)}for(;(i=ue.nextNode())!==null&&c.length<l;){if(i.nodeType===1){if(i.hasAttributes())for(let f of i.getAttributeNames())if(f.endsWith(mt)){let h=x[o++],y=i.getAttribute(f).split(X),k=/([.?@])?(.*)/.exec(h);c.push({type:1,index:s,name:k[2],strings:y,ctor:k[1]==="."?ze:k[1]==="?"?Ke:k[1]==="@"?Je:ge}),i.removeAttribute(f)}else f.startsWith(X)&&(c.push({type:6,index:s}),i.removeAttribute(f));if(Yt.test(i.tagName)){let f=i.textContent.split(X),h=f.length-1;if(h>0){i.textContent=Ve?Ve.emptyScript:"";for(let y=0;y<h;y++)i.append(f[y],Pe()),ue.nextNode(),c.push({type:2,index:++s});i.append(f[h],Pe())}}}else if(i.nodeType===8)if(i.data===ht)c.push({type:2,index:s});else{let f=-1;for(;(f=i.data.indexOf(X,f+1))!==-1;)c.push({type:7,index:s}),f+=X.length-1}s++}}static createElement(n,e){let r=me.createElement("template");return r.innerHTML=n,r}};function he(t,n,e=t,r){if(n===L)return n;let i=r!==void 0?e._$Co?.[r]:e._$Cl,s=je(n)?void 0:n._$litDirective$;return i?.constructor!==s&&(i?._$AO?.(!1),s===void 0?i=void 0:(i=new s(t),i._$AT(t,e,r)),r!==void 0?(e._$Co??=[])[r]=i:e._$Cl=i),i!==void 0&&(n=he(t,i._$AS(t,n.values),i,r)),n}var He=class{constructor(n,e){this._$AV=[],this._$AN=void 0,this._$AD=n,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(n){let{el:{content:e},parts:r}=this._$AD,i=(n?.creationScope??me).importNode(e,!0);ue.currentNode=i;let s=ue.nextNode(),o=0,l=0,c=r[0];for(;c!==void 0;){if(o===c.index){let m;c.type===2?m=new xe(s,s.nextSibling,this,n):c.type===1?m=new c.ctor(s,c.name,c.strings,this,n):c.type===6&&(m=new We(s,this,n)),this._$AV.push(m),c=r[++l]}o!==c?.index&&(s=ue.nextNode(),o++)}return ue.currentNode=me,i}p(n){let e=0;for(let r of this._$AV)r!==void 0&&(r.strings!==void 0?(r._$AI(n,r,e),e+=r.strings.length-2):r._$AI(n[e])),e++}},xe=class t{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(n,e,r,i){this.type=2,this._$AH=d,this._$AN=void 0,this._$AA=n,this._$AB=e,this._$AM=r,this.options=i,this._$Cv=i?.isConnected??!0}get parentNode(){let n=this._$AA.parentNode,e=this._$AM;return e!==void 0&&n?.nodeType===11&&(n=e.parentNode),n}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(n,e=this){n=he(this,n,e),je(n)?n===d||n==null||n===""?(this._$AH!==d&&this._$AR(),this._$AH=d):n!==this._$AH&&n!==L&&this._(n):n._$litType$!==void 0?this.$(n):n.nodeType!==void 0?this.T(n):Qt(n)?this.k(n):this._(n)}O(n){return this._$AA.parentNode.insertBefore(n,this._$AB)}T(n){this._$AH!==n&&(this._$AR(),this._$AH=this.O(n))}_(n){this._$AH!==d&&je(this._$AH)?this._$AA.nextSibling.data=n:this.T(me.createTextNode(n)),this._$AH=n}$(n){let{values:e,_$litType$:r}=n,i=typeof r=="number"?this._$AC(n):(r.el===void 0&&(r.el=Be.createElement(Xt(r.h,r.h[0]),this.options)),r);if(this._$AH?._$AD===i)this._$AH.p(e);else{let s=new He(i,this),o=s.u(this.options);s.p(e),this.T(o),this._$AH=s}}_$AC(n){let e=Gt.get(n.strings);return e===void 0&&Gt.set(n.strings,e=new Be(n)),e}k(n){gt(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,r,i=0;for(let s of n)i===e.length?e.push(r=new t(this.O(Pe()),this.O(Pe()),this,this.options)):r=e[i],r._$AI(s),i++;i<e.length&&(this._$AR(r&&r._$AB.nextSibling,i),e.length=i)}_$AR(n=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);n!==this._$AB;){let r=Vt(n).nextSibling;Vt(n).remove(),n=r}}setConnected(n){this._$AM===void 0&&(this._$Cv=n,this._$AP?.(n))}},ge=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(n,e,r,i,s){this.type=1,this._$AH=d,this._$AN=void 0,this.element=n,this.name=e,this._$AM=i,this.options=s,r.length>2||r[0]!==""||r[1]!==""?(this._$AH=Array(r.length-1).fill(new String),this.strings=r):this._$AH=d}_$AI(n,e=this,r,i){let s=this.strings,o=!1;if(s===void 0)n=he(this,n,e,0),o=!je(n)||n!==this._$AH&&n!==L,o&&(this._$AH=n);else{let l=n,c,m;for(n=s[0],c=0;c<s.length-1;c++)m=he(this,l[r+c],e,c),m===L&&(m=this._$AH[c]),o||=!je(m)||m!==this._$AH[c],m===d?n=d:n!==d&&(n+=(m??"")+s[c+1]),this._$AH[c]=m}o&&!i&&this.j(n)}j(n){n===d?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,n??"")}},ze=class extends ge{constructor(){super(...arguments),this.type=3}j(n){this.element[this.name]=n===d?void 0:n}},Ke=class extends ge{constructor(){super(...arguments),this.type=4}j(n){this.element.toggleAttribute(this.name,!!n&&n!==d)}},Je=class extends ge{constructor(n,e,r,i,s){super(n,e,r,i,s),this.type=5}_$AI(n,e=this){if((n=he(this,n,e,0)??d)===L)return;let r=this._$AH,i=n===d&&r!==d||n.capture!==r.capture||n.once!==r.once||n.passive!==r.passive,s=n!==d&&(r===d||i);i&&this.element.removeEventListener(this.name,this,r),s&&this.element.addEventListener(this.name,this,n),this._$AH=n}handleEvent(n){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,n):this._$AH.handleEvent(n)}},We=class{constructor(n,e,r){this.element=n,this.type=6,this._$AN=void 0,this._$AM=e,this.options=r}get _$AU(){return this._$AM._$AU}_$AI(n){he(this,n)}},en={M:mt,P:X,A:ht,C:1,L:Zt,R:He,D:Qt,V:he,I:xe,H:ge,N:Ke,U:Je,B:ze,F:We},jr=ut.litHtmlPolyfillSupport;jr?.(Be,xe),(ut.litHtmlVersions??=[]).push("3.3.3");var tn=(t,n,e)=>{let r=e?.renderBefore??n,i=r._$litPart$;if(i===void 0){let s=e?.renderBefore??null;r._$litPart$=i=new xe(n.insertBefore(Pe(),s),s,void 0,e??{})}return i._$AI(t),i};var bt=globalThis,w=class extends Y{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let n=super.createRenderRoot();return this.renderOptions.renderBefore??=n.firstChild,n}update(n){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(n),this._$Do=tn(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return L}};w._$litElement$=!0,w.finalized=!0,bt.litElementHydrateSupport?.({LitElement:w});var Br=bt.litElementPolyfillSupport;Br?.({LitElement:w});(bt.litElementVersions??=[]).push("4.2.2");var C=t=>(n,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(t,n)}):customElements.define(t,n)};var Ir={attribute:!0,type:String,converter:Ne,reflect:!1,hasChanged:qe},Lr=(t=Ir,n,e)=>{let{kind:r,metadata:i}=e,s=globalThis.litPropertyMetadata.get(i);if(s===void 0&&globalThis.litPropertyMetadata.set(i,s=new Map),r==="setter"&&((t=Object.create(t)).wrapped=!0),s.set(e.name,t),r==="accessor"){let{name:o}=e;return{set(l){let c=n.get.call(this);n.set.call(this,l),this.requestUpdate(o,c,t,!0,l)},init(l){return l!==void 0&&this.C(o,void 0,t,l),l}}}if(r==="setter"){let{name:o}=e;return function(l){let c=this[o];n.call(this,l),this.requestUpdate(o,c,t,!0,l)}}throw Error("Unsupported decorator location: "+r)};function v(t){return(n,e)=>typeof e=="object"?Lr(t,n,e):((r,i,s)=>{let o=i.hasOwnProperty(s);return i.constructor.createProperty(s,r),o?Object.getOwnPropertyDescriptor(i,s):void 0})(t,n,e)}function b(t){return v({...t,state:!0,attribute:!1})}var fe=(t,n,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof n!="object"&&Object.defineProperty(t,n,e),e);function nn(t,n){return(e,r,i)=>{let s=o=>o.renderRoot?.querySelector(t)??null;if(n){let{get:o,set:l}=typeof r=="object"?e:i??(()=>{let c=Symbol();return{get(){return this[c]},set(m){this[c]=m}}})();return fe(e,r,{get(){let c=o.call(this);return c===void 0&&(c=s(this),(c!==null||this.hasUpdated)&&l.call(this,c)),c}})}return fe(e,r,{get(){return s(this)}})}}var T=$`
  :host {
    display: block;
    box-sizing: border-box;
    font-family: var(--font-sans);
    font-size: var(--text-body-size);
    line-height: 1.45;
    color: var(--ink);
  }
  *, *::before, *::after { box-sizing: border-box; }
  [hidden] { display: none !important; }
  h1, h2, h3, p { margin: 0; }
  a { color: var(--primary); text-decoration: none; }
  a:hover { text-decoration: underline; }
  :focus-visible { outline: 2px solid var(--primary); outline-offset: -2px; }
  .mono { font-family: var(--font-mono); font-size: var(--text-mono-size); }
  .muted { color: var(--ink-muted); }
  .meta { font-size: var(--text-meta-size); color: var(--ink-subtle); }
`,ne=$`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var ve=class extends w{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};ve.styles=[T,ne,$`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],p([v()],ve.prototype,"text",2),p([v({type:Boolean,reflect:!0,attribute:"on-sidebar"})],ve.prototype,"onSidebar",2),ve=p([C("erpl-section-label")],ve);var re=class extends Event{constructor(n,e,r,i){super("context-request",{bubbles:!0,composed:!0}),this.context=n,this.contextTarget=e,this.callback=r,this.subscribe=i??!1}};var we=class{constructor(n,e,r,i){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(s,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=s,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(s,o)),this.unsubscribe=o},this.host=n,e.context!==void 0){let s=e;this.context=s.context,this.callback=s.callback,this.subscribe=s.subscribe??!1}else this.context=e,this.callback=r,this.subscribe=i??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new re(this.context,this.host,this.t,this.subscribe))}};var Ge=class{get value(){return this.o}set value(n){this.setValue(n)}setValue(n,e=!1){let r=e||!Object.is(n,this.o);this.o=n,r&&this.updateObservers()}constructor(n){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:r}]of this.subscriptions)e(this.o,r)},n!==void 0&&(this.value=n)}addCallback(n,e,r){if(!r)return void n(this.value);this.subscriptions.has(n)||this.subscriptions.set(n,{disposer:()=>{this.subscriptions.delete(n)},consumerHost:e});let{disposer:i}=this.subscriptions.get(n);n(this.value,i)}clearCallbacks(){this.subscriptions.clear()}};var yt=class extends Event{constructor(n,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=n,this.contextTarget=e}},$e=class extends Ge{constructor(n,e,r){super(e.context!==void 0?e.initialValue:r),this.onContextRequest=i=>{if(i.context!==this.context)return;let s=i.contextTarget??i.composedPath()[0];s!==this.host&&(i.stopPropagation(),this.addCallback(i.callback,s,i.subscribe))},this.onProviderRequest=i=>{if(i.context!==this.context||(i.contextTarget??i.composedPath()[0])===this.host)return;let s=new Set;for(let[o,{consumerHost:l}]of this.subscriptions)s.has(o)||(s.add(o),l.dispatchEvent(new re(this.context,l,o,!0)));i.stopPropagation()},this.host=n,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new yt(this.context,this.host))}};function xt({context:t}){return(n,e)=>{let r=new WeakMap;if(typeof e=="object")return{get(){return n.get.call(this)},set(i){return r.get(this).setValue(i),n.set.call(this,i)},init(i){return r.set(this,new $e(this,{context:t,initialValue:i})),i}};{n.constructor.addInitializer((o=>{r.set(o,new $e(o,{context:t}))}));let i=Object.getOwnPropertyDescriptor(n,e),s;if(i===void 0){let o=new WeakMap;s={get(){return o.get(this)},set(l){r.get(this).setValue(l),o.set(this,l)},configurable:!0,enumerable:!0}}else{let o=i.set;s={...i,set(l){r.get(this).setValue(l),o?.call(this,l)}}}return void Object.defineProperty(n,e,s)}}}function N({context:t,subscribe:n}){return(e,r)=>{typeof r=="object"?r.addInitializer((function(){new we(this,{context:t,callback:i=>{e.set.call(this,i)},subscribe:n})})):e.constructor.addInitializer((i=>{new we(i,{context:t,callback:s=>{i[r]=s},subscribe:n})}))}}var ie=["used-by","depends-on","downstream","lineage","drivers"],$t=["graph","table"],wt={name:"discover"};function Ur(t){let[n="",e=""]=t.split("?",2),r=new URLSearchParams(e),i;try{i=n.split("/").filter(Boolean).map(decodeURIComponent)}catch{return wt}let[s,o,l]=i;if(i.length===0){let c=r.get("domain");return c?{name:"discover",domain:c}:wt}if(s==="admin"&&i.length===2&&(o==="sync"||o==="feed"))return{name:o};if(s==="curate"&&o&&i.length===2)return{name:"curate",id:o};if(s==="entity"&&o&&i.length===2)return{name:"entity",id:o};if(s==="entity"&&o&&i.length===3&&l==="relate"){let c=ie.find(x=>x===r.get("lens")),m=$t.find(x=>x===r.get("view"));return{name:"relate",id:o,...c&&{lens:c},...m&&{view:m}}}return wt}function P(t){switch(t.name){case"discover":return t.domain?`/?${new URLSearchParams({domain:t.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(t.id)}`;case"relate":{let n=new URLSearchParams({...t.lens&&{lens:t.lens},...t.view&&{view:t.view}}).toString();return`/entity/${encodeURIComponent(t.id)}/relate${n&&`?${n}`}`}case"curate":return`/curate/${encodeURIComponent(t.id)}`;case"sync":return"/admin/sync";case"feed":return"/admin/feed"}}var Qe=class{constructor(n=window){this.win=n;this.listeners=new Set;this.onPopState=()=>this.show(this.address());this.current=this.address(),n.addEventListener("popstate",this.onPopState)}get route(){return this.current}navigate(n,{replace:e=!1}={}){this.win.history[e?"replaceState":"pushState"](null,"",P(n)),this.show(n)}subscribe(n){return this.listeners.add(n),()=>this.listeners.delete(n)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return Ur(this.win.location.pathname+this.win.location.search)}show(n){this.current=n;for(let e of this.listeners)e(n)}};var _t="erpl-navigate";function F(t,n){t.dispatchEvent(new CustomEvent(_t,{detail:{route:n},bubbles:!0,composed:!0}))}function B(t,n,e){n.button!==0||n.metaKey||n.ctrlKey||n.shiftKey||n.altKey||(n.preventDefault(),F(t,e))}var O=Symbol.for("erpl-adt-transport");var Fr=["ABAP","DDIC","CDS","BW"],qr=t=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${vt`<path d=${t} />`}</svg>`,kt={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},W=class extends w{constructor(){super(...arguments);this.route={name:"discover"};this.failure=""}updated(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.stats=void 0,this.types=void 0,this.failure="",!!e)try{let[r,i]=await Promise.all([e.stats(),e.objectTypes()]);if(e!==this.transport)return;this.stats=r,this.types=i}catch(r){if(e!==this.transport)return;this.failure=r instanceof Error?r.message:String(r)}}render(){let{route:e,stats:r}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${vt`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:kt.discover,current:e.name==="entity"||e.name==="discover"&&!e.domain,count:r?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:kt.sync,current:e.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:kt.feed,current:e.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${Fr.map(i=>{let s=this.count(i);return this.link({name:"discover",domain:i},i,{current:e.name==="discover"&&e.domain===i,count:s,empty:s===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(r=>r.domain===e).reduce((r,i)=>r+i.count,0)}link(e,r,i){return a`<a
      href=${P(e)}
      class=${i.empty?"empty":""}
      aria-current=${i.current?"page":d}
      @click=${s=>B(this,s,e)}
    >
      ${i.icon?qr(i.icon):d}
      <span class="label">${r}</span>
      ${i.count===void 0?d:a`<span class="count">${i.count}</span>`}
      ${i.extra??d}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return d;let r=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${r} title=${r}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return d;let{schemaVersion:e,cacheSyncedAt:r}=this.stats,i=[e?`schema v${e}`:"",r?`synced ${r.slice(11,16)}`:""].filter(Boolean);return i.length===0?d:a`<footer title=${r??d}>${i.join(" · ")}</footer>`}};W.styles=[T,$`
      :host {
        display: flex;
        flex-direction: column;
        min-height: 0;
        background: var(--sidebar-bg);
        border-right: 1px solid var(--line);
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
      a[aria-current="page"] .count { color: inherit; }
      .alert { width: 7px; height: 7px; border-radius: 50%; background: var(--warning-dot); }
      footer {
        padding: var(--space-sm) var(--space-md);
        border-top: 1px solid var(--line);
        font-size: var(--text-meta-size);
        font-variant-numeric: tabular-nums;
        color: var(--ink-subtle-on-sidebar);
      }
    `],p([N({context:O,subscribe:!0}),v({attribute:!1})],W.prototype,"transport",2),p([v({attribute:!1})],W.prototype,"route",2),p([b()],W.prototype,"stats",2),p([b()],W.prototype,"types",2),p([b()],W.prototype,"failure",2),W=p([C("erpl-sidebar")],W);var Z={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},_e=t=>(...n)=>({_$litDirective$:t,values:n}),se=class{constructor(n){}get _$AU(){return this._$AM._$AU}_$AT(n,e,r){this._$Ct=n,this._$AM=e,this._$Ci=r}_$AS(n,e){return this.update(n,e)}update(n,e){return this.render(...e)}};var{I:Vr}=en,rn=t=>t;var on=t=>t.strings===void 0,sn=()=>document.createComment(""),ke=(t,n,e)=>{let r=t._$AA.parentNode,i=n===void 0?t._$AB:n._$AA;if(e===void 0){let s=r.insertBefore(sn(),i),o=r.insertBefore(sn(),i);e=new Vr(s,o,t,t.options)}else{let s=e._$AB.nextSibling,o=e._$AM,l=o!==t;if(l){let c;e._$AQ?.(t),e._$AM=t,e._$AP!==void 0&&(c=t._$AU)!==o._$AU&&e._$AP(c)}if(s!==i||l){let c=e._$AA;for(;c!==s;){let m=rn(c).nextSibling;rn(r).insertBefore(c,i),c=m}}}return e},oe=(t,n,e=t)=>(t._$AI(n,e),t),Hr={},Ce=(t,n=Hr)=>t._$AH=n,an=t=>t._$AH,Ye=t=>{t._$AR(),t._$AA.remove()};var Ct=_e(class extends se{constructor(t){if(super(t),t.type!==Z.PROPERTY&&t.type!==Z.ATTRIBUTE&&t.type!==Z.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!on(t))throw Error("`live` bindings can only contain a single expression")}render(t){return t}update(t,[n]){if(n===L||n===d)return n;let e=t.element,r=t.name;if(t.type===Z.PROPERTY){if(n===e[r])return L}else if(t.type===Z.BOOLEAN_ATTRIBUTE){if(!!n===e.hasAttribute(r))return L}else if(t.type===Z.ATTRIBUTE&&e.getAttribute(r)===n+"")return L;return Ce(t),n}});var ae=class extends w{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:d}
      </div>
      <slot name="actions"></slot>
    </div>`}};ae.styles=[T,$`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],p([v()],ae.prototype,"title",2),p([v()],ae.prototype,"subtitle",2),p([v({type:Boolean,reflect:!0})],ae.prototype,"entity",2),ae=p([C("erpl-page-header")],ae);var Te=class extends w{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};Te.styles=[T,$`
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
    `],p([v({reflect:!0})],Te.prototype,"kind",2),Te=p([C("erpl-pill")],Te);var Tt=["Public","Internal","Confidential"],zr=["definition","owner","lob","confidentiality"],Kr=t=>Tt.find(n=>n.toLowerCase()===t.toLowerCase())??t,Jr=t=>({definition:t.bizDefinition??"",owner:t.bizOwner??"",lob:t.bizLob??"",confidentiality:Kr(t.bizConfidentiality??"")}),ln=t=>t instanceof Error?t.message:String(t),q=class extends w{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error=""}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:r}=this;if(this.entity=void 0,this.saving=!1,this.error="",!e||!r)return;let i=()=>e===this.transport&&r===this.entityId;try{let s=await e.getEntity(r);if(!i())return;s&&(this.initial=this.draft=Jr(s)),this.entity=s}catch(s){i()&&(this.error=ln(s))}}changes(){let e={};for(let r of zr){let i=this.draft[r].trim();i!==this.initial[r].trim()&&(e[r]=i)}return e}back(){F(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:r,entityId:i}=this,s=this.changes();if(!(!r||this.saving||Object.keys(s).length===0)){this.saving=!0,this.error="";try{await r.annotate(i,s),i===this.entityId&&this.back()}catch(o){i===this.entityId&&(this.error=`Save failed: ${ln(o)}`)}finally{i===this.entityId&&(this.saving=!1)}}}edit(e){return r=>{this.draft={...this.draft,[e]:r.target.value}}}line(e,r){return a`<div>
      <label for=${e}>${r}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${Ct(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,r=["",...Tt,...e&&!Tt.includes(e)?[e]:[]];return a`<div>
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
            .value=${Ct(this.draft.definition)}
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
    `}};q.styles=[T,$`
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
      button.primary:hover { background: var(--primary-hover); }
      button:disabled { opacity: 0.5; cursor: default; }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([v({attribute:"entity-id"})],q.prototype,"entityId",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],q.prototype,"transport",2),p([b()],q.prototype,"entity",2),p([b()],q.prototype,"initial",2),p([b()],q.prototype,"draft",2),p([b()],q.prototype,"saving",2),p([b()],q.prototype,"error",2),q=p([C("erpl-curate")],q);var Xe=_e(class extends se{constructor(){super(...arguments),this.key=d}render(t,n){return this.key=t,n}update(t,[n,e]){return n!==this.key&&(Ce(t),this.key=n),e}});var cn=(t,n,e)=>{let r=new Map;for(let i=n;i<=e;i++)r.set(t[i],i);return r},dn=_e(class extends se{constructor(t){if(super(t),t.type!==Z.CHILD)throw Error("repeat() can only be used in text expressions")}dt(t,n,e){let r;e===void 0?e=n:n!==void 0&&(r=n);let i=[],s=[],o=0;for(let l of t)i[o]=r?r(l,o):o,s[o]=e(l,o),o++;return{values:s,keys:i}}render(t,n,e){return this.dt(t,n,e).values}update(t,[n,e,r]){let i=an(t),{values:s,keys:o}=this.dt(n,e,r);if(!Array.isArray(i))return this.ut=o,s;let l=this.ut??=[],c=[],m,x,f=0,h=i.length-1,y=0,k=s.length-1;for(;f<=h&&y<=k;)if(i[f]===null)f++;else if(i[h]===null)h--;else if(l[f]===o[y])c[y]=oe(i[f],s[y]),f++,y++;else if(l[h]===o[k])c[k]=oe(i[h],s[k]),h--,k--;else if(l[f]===o[k])c[k]=oe(i[f],s[k]),ke(t,c[k+1],i[f]),f++,k--;else if(l[h]===o[y])c[y]=oe(i[h],s[y]),ke(t,i[f],i[h]),h--,y++;else if(m===void 0&&(m=cn(o,y,k),x=cn(l,f,h)),m.has(l[f]))if(m.has(l[h])){let E=x.get(o[y]),K=E!==void 0?i[E]:null;if(K===null){let te=ke(t,i[f]);oe(te,s[y]),c[y]=te}else c[y]=oe(K,s[y]),ke(t,i[f],K),i[E]=null;y++}else Ye(i[h]),h--;else Ye(i[f]),f++;for(;y<=k;){let E=ke(t,c[k+1]);oe(E,s[y]),c[y++]=E}for(;f<=h;){let E=i[f++];E!==null&&Ye(E)}return this.ut=o,Ce(t,c),L}});var G=class extends w{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let r=new Set(this.open);r.delete(e)||r.add(e),this.open=r}cells(e,r=""){return e.map((i,s)=>a`<div class="cell ${r}" style="flex-grow:${this.columns?.[s]??1}">${i}</div>`)}renderRow(e,r,i){let s=e.detail!==void 0&&e.detail!==null,o=s&&this.open.has(r),l=s?()=>this.toggle(r):e.onClick,c=m=>{m.target!==m.currentTarget||m.key!=="Enter"&&m.key!==" "||(m.preventDefault(),l?.())};return a`<div class="item">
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
      ${dn(this.rows,(r,i)=>r.id??`#${i}`,(r,i)=>this.renderRow(r,r.id??`#${i}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:d}
    `}};G.styles=[T,ne,$`
      .line { display: flex; align-items: center; gap: var(--space-sm); min-height: 30px; padding: 5px 0; }
      .cell { flex-basis: 0; min-width: 0; overflow-wrap: anywhere; }
      .chevron { width: 12px; flex: none; color: var(--ink-subtle); }
      .head { border-bottom: 1px solid var(--line); }
      .item + .item { border-top: 1px solid var(--line); }
      .row[tabindex] { cursor: pointer; }
      .row[tabindex]:hover { background: var(--inset-bg); }
      .detail { background: var(--inset-bg); padding: var(--space-xs) var(--space-sm) var(--space-xs) 24px; }
      .empty { padding: var(--space-xs) 0; color: var(--ink-subtle); }
    `],p([v({attribute:!1})],G.prototype,"header",2),p([v({attribute:!1})],G.prototype,"rows",2),p([v({attribute:!1})],G.prototype,"columns",2),p([v({attribute:"empty-text"})],G.prototype,"emptyText",2),p([b()],G.prototype,"open",2),G=p([C("erpl-divided-table")],G);var Re=class extends w{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(e=>a`<dt class="muted">${e.label}</dt><dd class=${e.mono?"mono":""}>${e.value??""}</dd>`)}
    </dl>`}};Re.styles=[T,$`
      dl { display: grid; grid-template-columns: var(--kv-key-width, 160px) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
    `],p([v({attribute:!1})],Re.prototype,"entries",2),Re=p([C("erpl-kv-table")],Re);var be=t=>t.filter(n=>n.value!==null&&n.value!==void 0&&n.value!=="");function Ze(t,n){return t===null?null:t?n?`Yes (${n})`:"Yes":"No"}function Rt(t){return t.constant!==null?`constant '${t.constant}'`:t.source??(t.isNull?"null":"")}function pn(t){let n=Array.from({length:Math.max(t.leftFields.length,t.rightFields.length)},(r,i)=>`${t.leftFields[i]??"?"} = ${t.rightFields[i]??"?"}`).join(", "),e=Object.entries(t.properties).map(([r,i])=>`${r} ${i}`);return[n,...e].filter(Boolean).join(" · ")}function Se(t,n){return t?n?a`${t} (${n})`:t:null}function un(t,n){return[t.formula,t.constant!==null?`constant '${t.constant}'`:null,t.lookupObject!==null?a`${["lookup",t.lookupType].filter(Boolean).join(" ")} ${n(t.lookupObject)}`:null,[t.routineClass,t.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((r,i)=>a`${i?" · ":""}${r}`)}function mn(t){return[t.kind,[t.className,t.method].filter(Boolean).join("=>"),t.field].filter(Boolean).join(" · ")}function hn(t,{block:n,name:e}){let r=be([{label:"Type",value:t.type},{label:"Source",value:Se(e(t.sourceName),t.sourceType),mono:!0},{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Target",value:Se(e(t.targetName),t.targetType),mono:!0},{label:"Update mode",value:t.updateMode},{label:"Semantic group",value:t.semanticGroup.join(", "),mono:!0},{label:"Filter routine",value:t.filterRoutine,mono:!0},...t.settings.map(([s,o])=>({label:s,value:o,mono:!0})),{label:"Program flow",value:t.flow.join(" → ")}]),i=t.filters.map((s,o)=>({id:`filter-${o}`,cells:[a`<span class="mono">${s.field}</span>`,a`<span class="mono">${s.condition}</span>`,s.selected?"Yes":""],detail:s.routine?a`<pre class="mono" style="margin:0;overflow-x:auto">${s.routine}</pre>`:void 0}));return[n("dtp","Data transfer process",a`<erpl-kv-table .entries=${r}></erpl-kv-table>`),i.length?n("dtp-filters","Filters",a`<erpl-divided-table
          .header=${["Field","Selection","Selected"]}
          .columns=${[2,4,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}function gn(t,{block:n}){let e=be([{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Type",value:t.type},{label:"Delta process",value:t.deltaProcess,mono:!0},{label:"Application component",value:t.applicationComponent,mono:!0},{label:"Adapter",value:t.adapter,mono:!0},...t.delta.map(([s,o])=>({label:s,value:o,mono:!0}))]),r=t.segments.map(s=>({id:s.id,cells:[a`<span class="mono">${s.id}</span>`,s.description,[s.psaVersion&&`PSA version ${s.psaVersion}`,(s.dateFrom||s.dateTo)&&`valid ${s.dateFrom??""} – ${s.dateTo??""}`,s.language&&`language ${s.language}`].filter(Boolean).join(" · ")]})),i=t.fields.map(s=>({id:s.name,cells:[a`<span class="mono">${s.name}</span>`,s.dataType,a`<span class="mono">${s.conversion}</span>`,s.transfer===null?"":s.transfer?"Yes":"No"]}));return[n("rsds","DataSource",a`<erpl-kv-table .entries=${e}></erpl-kv-table>`),r.length?n("segments","Segments",a`<erpl-divided-table
          .header=${["Segment","Description","Technical"]}
          .columns=${[1,2,4]}
          .rows=${r}
        ></erpl-divided-table>`):d,i.length?n("rsds-fields","Transfer and conversion",a`<erpl-divided-table
          .header=${["Field","Type","Conversion","Transfer"]}
          .columns=${[3,1,1,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}var Wr={rows:"Rows",columns:"Columns",free:"Free"},Gr={CharacteristicValue:"characteristic value",HierarchyNodes:"hierarchy nodes",Hierarchy:"hierarchy",Formula:"formula",Text:"text",SingleValue:"single value",SeveralSingleValues:"several single values",Interval:"interval",SelectionOption:"selection option",Optional:"optional",Mandatory:"mandatory",MandatoryWithInitial:"mandatory, initial allowed",UserEntry:"manual entry",SAPExit:"SAP exit",CustomerExit:"customer exit",ReplacementPath:"replacement path",Authorization:"authorization"},fn=(...t)=>t.filter(Boolean).map(n=>Gr[n]??n).join(" · "),ye=t=>a`<span class="mono">${t}</span>`,Qr=(t,{name:n})=>({id:t.name,cells:[a`<div class="mono">${t.name}</div>${t.description?a`<div class="meta">${t.description}</div>`:d}`,ye(n(t.infoObject)),fn(t.type,t.represents),fn(t.inputType,t.processing),ye(t.defaults.join(", "))]});function vn(t,n){let{block:e,name:r}=n,i=(s,o,l,c,m)=>m.length?e(s,o,a`<erpl-divided-table
          .header=${l}
          .columns=${c}
          .rows=${m}
        ></erpl-divided-table>`):d;return[e("query","Query",a`<erpl-kv-table
      .entries=${t.infoProvider?[{label:"Provider",value:r(t.infoProvider),mono:!0}]:[]}
    ></erpl-kv-table>`),i("axes","Rows, columns, free characteristics",["Axis","Characteristic","Description"],[1,3,4],t.characteristics.map(s=>({id:`${s.axis}/${s.name}`,cells:[Wr[s.axis],ye(s.structure?s.name:r(s.name)),s.title]}))),i("filters","Filters and default values",["Characteristic","Selection","Kind"],[2,5,1],t.filters.map((s,o)=>({id:`${o}/${s.name}`,cells:[ye(r(s.name)),ye(s.condition),s.kind]}))),i("variables","Variables",["Variable","InfoObject","Type","Entry","Default"],[6,5,5,5,3],t.variables.map(s=>Qr(s,n))),i("keyfigures","Key figures",["Key figure","Kind","Definition"],[6,3,10],t.keyFigures.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.name,s.kind,ye(s.exception&&!s.definition?.includes("[exception")?`${s.definition??""} [exception: ${s.exception}]`:s.definition)]}))),i("conditions","Conditions and exceptions",["Name","Kind","Rule"],[3,2,4],t.conditions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.name,s.active?s.kind:`${s.kind} (inactive)`,ye(s.rules.join("; "))]})))]}var et=()=>({refs:new Map,inputs:new Map});var Yr=new Set(["lineage","xref","elem-provider"]);async function bn(t){let n=await t(),e=[...n.edges];for(;n.nextCursor!==null;)n=await t(n.nextCursor),e.push(...n.edges);return e}async function yn(t,n){let e=et(),{id:r,bw:i}=n,s=i&&(i.query||i.trfn||i.dtp);if(!i||!(i.infoObject||i.hcpr||s))return e;let o=async()=>{let c=await bn(m=>t.edgesFrom(r,{maxResults:500,cursor:m}));for(let m of c)m.resolution==="resolved"&&m.toTechnicalName&&e.refs.set(m.toTechnicalName,m.toId)},l=async()=>{let c=await bn(m=>t.whereUsed(r,{maxResults:500,cursor:m}));for(let m of c)m.fromTechnicalName&&(m.kind==="hcpr_input"?e.inputs.set(m.fromTechnicalName,m.fromId):s&&Yr.has(m.kind)&&e.refs.set(m.fromTechnicalName,m.fromId))};return await Promise.allSettled([o(),i.hcpr||s?l():Promise.resolve()]),e}var Xr=200,Zr={NAV:"navigation",DIS:"display"},Q=class extends w{constructor(){super(...arguments);this.references=et();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:r}=this;if(this.references=et(),!e||!r)return;let i=await yn(r,e);e===this.entity&&r===this.transport&&(this.references=i)}name(e,r=this.references.refs){if(!e)return e;let i=r.get(e);if(!i)return e;let s={name:"entity",id:i};return a`<a href=${P(s)} @click=${o=>B(this,o,s)}>${e}</a>`}block(e,r,i){return a`<section data-block=${e}>
      <erpl-section-label .text=${r}></erpl-section-label>
      ${i}
    </section>`}unread(e){if(e.schemaComplete)return d;let r=Math.max(e.unknownPartsTotal,e.unknownParts.length),i=r?`${r} ${r===1?"part":"parts"} not read`:"Some parts not read",s=r-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${i} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul class="mono">${e.unknownParts.map(o=>a`<li>${o}</li>`)}</ul>
            ${s>0?a`<p class="meta">… and ${s} more</p>`:d}`:d}
    </div>`}infoObject(e){let r=e.stockCoverage,i=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),s=(m,x)=>({label:m,value:x&&this.name(x),mono:!0}),o=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:s("Reference characteristic",e.exceptionRefIobj),l=be([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},o,s("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},s("Inflow",e.inflowIobj),s("Outflow",e.outflowIobj),s("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:r?.periods},{label:"Stock coverage calculation",value:r?.calculationType},s("Stock key figure",r?.stockKeyfigure??null),s("Demand key figure",r?.demandKeyfigure??null),{label:"Time granularity",value:r?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((m,x)=>a`${x?", ":""}${this.name(m)}`):null,mono:!0},{label:"Master data",value:Ze(e.hasMasterData)},{label:"Texts",value:Ze(e.hasTexts,i)},{label:"Hierarchies",value:Ze(e.hasHierarchies,e.hierarchyTimeDependency)}]),c=e.attributes.map(m=>({id:m.name,cells:[a`<span class="mono">${this.name(m.name)}</span>`,[m.type&&(Zr[m.type]??m.type),m.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${m.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${l}></erpl-kv-table>`)}
      ${c.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${c}
          ></erpl-divided-table>`):d}
    `}nodes(e){let r=[...e.nodes];for(let{node:i}of e.inputs)r.some(s=>s.name===i)||r.push({name:i,type:null,isDefault:!1,joins:[]});return r.map(i=>{let s=e.inputs.filter(o=>o.node===i.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(e.mappings.filter(l=>l.node===i.name&&l.input===o.input).length)]}));return this.block(`node-${i.name}`,`${i.type??"node"} ${i.name}`,a`
        ${i.joins.map(o=>a`<p class="join mono">Join: ${pn(o)}</p>`)}
        ${s.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${s}
            ></erpl-divided-table>`:d}
      `)})}mappings(e){if(!e.mappings.length)return d;let r=this.filter.trim().toLowerCase(),i=r?e.mappings.filter(c=>[c.target,Rt(c),c.input,c.node].some(m=>m.toLowerCase().includes(r))):e.mappings,s=new Set(e.mappings.map(c=>c.node)).size>1,o=i.slice(0,Xr).map(c=>({id:`${c.node}/${c.input}/${c.target}`,cells:[a`<span class="mono">${this.name(c.target)}</span>`,a`<span class="mono">← ${Rt(c)}</span>`,a`<span class="mono muted">${c.input}</span>`,...s?[a`<span class="mono muted">${c.node}</span>`]:[]]})),l=i.length-o.length;return this.block("mappings","Mappings",a`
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
    `)}transformation(e){let r=be([{label:"Source",value:Se(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:Se(this.name(e.targetName),e.targetType),mono:!0}]),i=e.rules.map((o,l)=>({id:`rule-${l}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${un(o,c=>this.name(c))}</span>`]})),s=e.routines.map((o,l)=>({id:`routine-${l}`,cells:[a`<span class="mono">${mn(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${r}></erpl-kv-table>`)}
      ${i.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${i}
          ></erpl-divided-table>`):d}
      ${s.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${s}></erpl-divided-table>`):d}
    `}other(e){if(e.infoObject||e.adso||e.hcpr||e.trfn||e.query||e.dtp||e.rsds)return d;let r=Object.keys(e.raw).filter(i=>i!=="schema_complete"&&!i.startsWith("unknown_parts"));return r.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${r.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):d}render(){let e=this.entity?.bw;if(!e)return d;let r=e.adso?be([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[],i={block:(s,o,l)=>this.block(s,o,l),name:s=>this.name(s)};return a`
      ${this.unread(e)}
      ${e.query?vn(e.query,i):d}
      ${e.dtp?hn(e.dtp,i):d}
      ${e.rsds?gn(e.rsds,i):d}
      ${e.infoObject?this.infoObject(e.infoObject):d}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${r}></erpl-kv-table>`):d}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:d}
      ${e.trfn?this.transformation(e.trfn):d}
      ${this.other(e)}
    `}};Q.styles=[T,$`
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
    `],p([v({attribute:!1})],Q.prototype,"entity",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],Q.prototype,"transport",2),p([b()],Q.prototype,"references",2),p([b()],Q.prototype,"filter",2),p([b()],Q.prototype,"showUnread",2),Q=p([C("erpl-bw-section")],Q);var I=t=>typeof t=="object"&&t!==null&&!Array.isArray(t),S=t=>I(t)?t:null,_=t=>Array.isArray(t)?t.filter(I):[],g=t=>typeof t=="string"?t:null;function u(t){return typeof t=="string"?t===""?null:t:typeof t=="number"||typeof t=="boolean"?String(t):null}var J=t=>Array.isArray(t)?t.map(u).filter(n=>n!==null):[],R=t=>typeof t=="number"?Math.trunc(t):null,A=t=>typeof t=="boolean"?t:null;function tt(t,n){let e=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate()),r=Math.round((e(n)-e(t))/864e5);return r===0?"today":r===1?"yesterday":r>1&&r<=7?`${r} days ago`:new Date(e(t)).toISOString().slice(0,10)}function xn(t){return["changed","added","removed","unchanged"].filter(e=>(t[e]??0)>0).map(e=>`${t[e]} ${e}`).join(" · ")||"No changes"}var ei={uses:"uses",uses_iobj:"uses",unit_of:"Unit",exception_ref:"Exception aggregation reference",hcpr_input:"Input",reference:"Reference characteristic",noncumulative_flow:"Non-cumulative flow",trfn_lookup:"Lookup",lineage:"Data flow",xref:"Cross-reference","elem-provider":"Query provider",fk:"Foreign key"};function nt(t){let n=t.replace(/[_-]+/g," ");return ei[t]??n.charAt(0).toUpperCase()+n.slice(1)}var ti=7;function $n(t){if(!t)return null;let n=new Date(t.replace(" ","T"));return Number.isNaN(n.getTime())?null:n}function _n(t,n){let e=$n(t.extractedAt);return[t.domain,t.objectType,t.technicalName,e&&`extracted ${tt(e,n)}`].filter(Boolean).join(" · ")}function kn(t,n){if(t.bw&&(!t.bw.schemaComplete||t.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(t.isCurated)return{kind:"success",label:"Curated"};let e=$n(t.extractedAt),r=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate());return e&&(r(n)-r(e))/864e5>ti?{kind:"neutral",label:"Stale"}:null}var ni=["Public","Internal","Confidential"];function ri(t){return ni.find(e=>e.toLowerCase()===t?.toLowerCase())??t}var Cn=t=>t.filter(n=>!!n.value);function Tn(t){return Cn([{label:"Definition",value:t.bizDefinition},{label:"Owner",value:t.bizOwner},{label:"Line of business",value:t.bizLob},{label:"Confidentiality",value:ri(t.bizConfidentiality)},{label:"Curated by",value:t.bizCuratedBy},{label:"Curated at",value:t.bizCuratedAt?.slice(0,16)}])}function Rn(t){if(!t.dataType)return"";let n=t.notes?.precision,e=t.length??(typeof n=="number"?n:null);return e===null?t.dataType:`${t.dataType}(${t.decimals?`${e},${t.decimals}`:e})`}function ii(t){return I(t)?[[t.low,t.high].filter(e=>e!==void 0&&e!=="").join(" – "),t.text].filter(Boolean).join(" "):String(t)}var si=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function oi(t){return t.annotations?t.annotations.map(String):Object.entries(t.notes??{}).filter(([n,e])=>!si.has(n)&&!(n==="info_object"&&e===t.name)).map(([n,e])=>`${n}: ${typeof e=="object"?JSON.stringify(e):e}`)}var wn=t=>t.length?a`${t.map(n=>a`<div>${n}</div>`)}`:null;function Sn(t){return Cn([{label:"Check table",value:t.checkTable,mono:!0},{label:"Fixed values",value:wn((t.fixedValues??[]).map(ii))},{label:"Aggregation",value:t.aggregation},{label:"Unit",value:t.unit,mono:!0},{label:"Exception aggregation",value:t.exceptionAggregation},{label:"Non-cumulative",value:t.nonCumulative?"Yes":null},{label:"Formula",value:t.formula,mono:!0},{label:"Source expression",value:t.sourceExpression,mono:!0},{label:"Annotations",value:wn(oi(t)),mono:!0}])}var V=class extends w{constructor(){super(...arguments);this.entityId="";this.readOnly=!1;this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let r=this.renderRoot.querySelector(".more");r&&!e.composedPath().includes(r)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let r=await this.transport.getEntity(this.entityId);e===this.request&&(this.entity=r)}catch(r){e===this.request&&(this.failure=r instanceof Error?r.message:String(r))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,r){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,F(this,r)}}>${e}</button>`}link(e,r,i=""){return a`<a class=${i} href=${P(e)}
      @click=${s=>B(this,s,e)}>${r}</a>`}renderHeader(e,r){let i=kn(e,r);return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}>
        ${i?a`<erpl-pill slot="pill" kind=${i.kind}>${i.label}</erpl-pill>`:d}
        ${this.readOnly?d:a`<div slot="actions" class="actions">
          ${this.link({name:"curate",id:e.id},"Curate","primary")}
          <div class="more" @keydown=${this.closeMenu}>
            <button aria-label="More actions" aria-haspopup="menu" aria-expanded=${String(this.menuOpen)}
              @click=${()=>this.menuOpen=!this.menuOpen}>…</button>
            ${this.menuOpen?a`<div role="menu">
                  ${this.menuItem("Export",{name:"feed"})}
                  ${this.menuItem("Relationships",{name:"relate",id:e.id})}
                </div>`:d}
          </div>
        </div>`}
      </erpl-page-header>
      <div class="subtitle mono">${_n(e,r)}</div>
    </header>`}renderContext(e){let r=Tn(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${r.length?a`<erpl-kv-table .entries=${r}></erpl-kv-table>`:a`<p class="muted">Not curated yet${this.readOnly?d:a` · ${this.link({name:"curate",id:e.id},"Add business context")}`}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return d;let r=e.fields.map(i=>{let s=Sn(i);return{id:i.name,cells:[a`<span class="mono">${i.name}</span>${i.isKey?a` <span class="meta">key</span>`:d}`,i.role?.replace(/_/g," ")??"",a`<span class="mono">${Rn(i)}</span>`,i.description??""],detail:s.length?a`<erpl-kv-table .entries=${s}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${Xe(e.id,a`<erpl-divided-table .header=${["Name","Role","Type","Description"]}
          .columns=${[3,2,2,4]} .rows=${r}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.entity;if(e===void 0)return a`<p class="note">Loading…</p>`;if(e===null)return a`<p class="note">This entity is not in the catalog.</p>`;let r=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(e,r)} ${this.renderContext(e)}
      ${e.bw?a`<erpl-bw-section .entity=${e} .transport=${this.transport}></erpl-bw-section>`:d}
      ${this.renderFields(e)}
    </div>`}};V.styles=[T,$`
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
    `],p([v({attribute:"entity-id"})],V.prototype,"entityId",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],V.prototype,"transport",2),p([v({attribute:"read-only",type:Boolean})],V.prototype,"readOnly",2),p([v({attribute:!1})],V.prototype,"now",2),p([b()],V.prototype,"entity",2),p([b()],V.prototype,"failure",2),p([b()],V.prototype,"menuOpen",2),V=p([C("erpl-entity-page")],V);var On="http://www.w3.org/2000/svg",An="http://www.w3.org/1999/xlink",ai=new Set(["svg","g","defs","desc","title","rect","circle","ellipse","line","polyline","polygon","path","text","tspan","marker","linearGradient","radialGradient","stop","clipPath","pattern","mask"]);function li(t){return!/url\s*\((?!\s*["']?\s*#)/i.test(t)}function ci(t){let n=t.localName.toLowerCase(),e=t.value;return t.name.toLowerCase().startsWith("on")||n.startsWith("on")||t.name==="xmlns"||t.name.startsWith("xmlns:")||t.name.startsWith("xml:")?!1:n==="href"||n.endsWith(":href")||n==="src"?e.trim().startsWith("#"):n==="style"&&(e.includes("\\")||e.includes("@"))?!1:li(e)}function En(t){let n=document.createElementNS(On,t.localName);for(let e of t.attributes)ci(e)&&(e.namespaceURI===An?n.setAttributeNS(An,e.name,e.value):e.name.includes(":")||n.setAttribute(e.name,e.value));for(let e of t.childNodes)e.nodeType===Node.TEXT_NODE?n.append(e.textContent??""):e.nodeType===Node.ELEMENT_NODE&&Nn(e)&&n.append(En(e));return n}var Nn=t=>(t.namespaceURI===On||t.namespaceURI===null)&&ai.has(t.localName);function Dn(t){let n=new DOMParser().parseFromString(t,"image/svg+xml"),e=n.documentElement;return!e||e.localName!=="svg"||!Nn(e)||n.getElementsByTagName("parsererror").length?null:En(e)}var di="erpl-graph-state",Pn="(prefers-color-scheme: dark)";function pi(){let t=document.documentElement.dataset.theme;return t==="light"||t==="dark"?t:window.matchMedia?.(Pn).matches?"dark":"light"}var H=class extends w{constructor(){super(...arguments);this.entityId="";this.direction="both";this.depth=3;this.thumbnail=!1;this.unavailable="";this.request=0;this.onScheme=()=>void this.load()}connectedCallback(){super.connectedCallback(),this.scheme=window.matchMedia?.(Pn),this.scheme?.addEventListener("change",this.onScheme)}disconnectedCallback(){this.scheme?.removeEventListener("change",this.onScheme),super.disconnectedCallback()}willUpdate(e){["entityId","direction","depth","transport"].some(r=>e.has(r))&&(this.picture=void 0,this.unavailable="",this.load())}updated(){let e=this.unavailable?"none":this.picture?this.picture.diagram.edges.length?"ready":"empty":"loading";this.dataset.state!==e&&(this.dataset.state=e,this.dispatchEvent(new CustomEvent(di,{detail:e})))}async load(){let e=++this.request,{transport:r,entityId:i,direction:s,depth:o}=this;if(!(!r||!i))try{let l=await r.lineageDiagram(i,{direction:s,maxDepth:o,variant:pi()});if(e!==this.request)return;let c=l.renderer!=="none"&&l.svg?Dn(l.svg):null;if(!c){this.picture=void 0,this.unavailable=l.reason??"the server sent no picture";return}this.unavailable="",this.picture={diagram:l,svg:this.prepare(c,l)}}catch(l){if(e!==this.request)return;this.picture=void 0,this.unavailable=l instanceof Error?l.message:String(l)}}prepare(e,r){let i=Number.parseFloat(e.getAttribute("width")??"")||0;e.removeAttribute("height"),e.setAttribute("width","100%"),i&&!this.thumbnail&&(e.style.minWidth=`${i}px`,e.style.maxWidth=`${i*1.25}px`),e.setAttribute("role","group"),e.setAttribute("aria-label",e.getAttribute("data-summary")??"Lineage diagram");let s=new Map(r.nodes.map(o=>[o.id,o]));for(let o of e.querySelectorAll("rect[data-node]")){let l=s.get(o.getAttribute("data-node"));if(!l||(l.id===this.entityId&&(o.classList.add("current"),o.setAttribute("aria-current","true")),this.thumbnail))continue;o.setAttribute("tabindex","0"),o.setAttribute("role","link");let c=l.displayName===l.technicalName?"":l.displayName;o.setAttribute("aria-label",[l.technicalName,l.objectType,c].filter(Boolean).join(", "))}return e}open(e){let i=e.target.closest("rect[data-node]")?.getAttribute("data-node");this.thumbnail||!i||!this.picture?.diagram.nodes.some(s=>s.id===i)||(e.preventDefault(),F(this,{name:"entity",id:i}))}onKey(e){(e.key==="Enter"||e.key===" ")&&this.open(e)}render(){if(this.unavailable)return this.thumbnail?d:a`<p class="meta note">No graph: ${this.unavailable}</p><slot name="fallback"></slot>`;let e=this.picture;if(!e)return this.transport&&this.entityId?a`<p class="meta">Loading…</p>`:d;let{diagram:r,svg:i}=e;if(this.thumbnail){let s={name:"relate",id:this.entityId,lens:"lineage",view:"graph"};return a`<a href=${P(s)} aria-label="Open the lineage graph"
        @click=${o=>B(this,o,s)}><div class="canvas">${i}</div></a>`}return a`<div class="canvas" @click=${this.open} @keydown=${this.onKey}>${i}</div>
      ${r.edges.length?d:a`<p class="meta note">No data flow is recorded for this entity.</p>`}
      ${r.truncated?a`<p class="meta note">Not everything is shown: the lineage goes on beyond this graph.</p>`:d}`}};H.styles=[T,$`
      .canvas { overflow: auto; }
      .canvas > svg { display: block; height: auto; margin: 0 auto; }
      rect[data-node] { cursor: pointer; }
      rect[data-node]:hover { stroke: var(--primary); stroke-width: 2px; }
      rect[data-node].current { fill: var(--primary-soft); stroke: var(--primary); stroke-width: 2.5px; }
      rect[data-node]:focus-visible { outline: none; stroke: var(--primary); stroke-width: 4px; }
      :host([thumbnail]) rect[data-node] { pointer-events: none; }
      a { display: block; }
      .note { margin-top: var(--space-xs); }
    `],p([v({attribute:"entity-id"})],H.prototype,"entityId",2),p([v()],H.prototype,"direction",2),p([v({type:Number})],H.prototype,"depth",2),p([v({type:Boolean,reflect:!0})],H.prototype,"thumbnail",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],H.prototype,"transport",2),p([b()],H.prototype,"picture",2),p([b()],H.prototype,"unavailable",2),H=p([C("erpl-lineage-graph")],H);var ui=new Set(["hcpr_input","lineage","field_mapping","xref","elem-provider"]);function St(t){return ui.has(t.kind)||t.kind==="uses"&&t.fromObjectType!=="FUGR/FF"}var Ie=t=>St(t)?0:1;function rt(t,n,e){let r=t==="depends-on";return[...n.filter(i=>St(i)!==r).map(i=>({edge:i,side:"to"})),...e.filter(i=>St(i)===r).map(i=>({edge:i,side:"from"}))]}function jn(t){let n=e=>g(e)?.slice(0,16);return[{label:"System",value:g(t.system_sid)},{label:t.domain==="BW"?"InfoArea":"Package",value:g(t.package_or_infoarea)},{label:"Changed by",value:g(t.changed_by)},{label:"Changed at",value:n(t.changed_at)},{label:"Extracted",value:n(t.extracted_at)}].filter(e=>!!e.value)}async function At(t){let n=await t(),e=[...n.edges];for(;n.nextCursor!==null;)n=await t(n.nextCursor),e.push(...n.edges);return e}var Bn=(t,n)=>t.name<n.name?-1:t.name>n.name?1:t.what<n.what?-1:t.what>n.what?1:0;function In(t,n,e){let r=n==="from"?t.fromId:t.toId,i=n==="from"?t.fromTechnicalName:t.toTechnicalName,s=n==="from"?t.fromDisplayName:t.toDisplayName;return{id:i===null?null:r,name:i??r,what:e,title:i===null?"Not in the catalog":s&&s!==i?s:void 0,unsure:i===null}}function Ln(t){return[...new Map(t.map(({edge:e,side:r})=>[`${r==="from"?e.fromId:e.toId} ${e.kind}`,{rank:Ie(e),row:In(e,r,nt(e.kind))}])).values()].sort((e,r)=>e.rank-r.rank||Bn(e.row,r.row)).map(({row:e})=>e)}function Mn(t,n){let e=new Map;for(let r of t){let i=r.depth??1,s=e.get(r.toId);r.toId!==n&&(!s||i<(s.depth??1))&&e.set(r.toId,r)}return[...e.values()].map(r=>({edge:r,depth:r.depth??1})).map(({edge:r,depth:i})=>({depth:i,row:In(r,"to",`${i} ${i===1?"hop":"hops"}`)})).sort((r,i)=>r.depth-i.depth||Bn(r.row,i.row)).map(({row:r})=>r)}var Un=500,Fn=3,mi=2,qn=20,M=class extends w{constructor(){super(...arguments);this.entityId="";this.noLineage=!1;this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.pictured=!1;this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1,this.pictured=!1;let{transport:r,entityId:i}=this;if(!r||!i)return;let s=async(c,m)=>{try{let x=await m();e===this.request&&(this.loaded={...this.loaded,[c]:x})}catch(x){let f=x instanceof Error?x.message:String(x);e===this.request&&(this.failures={...this.failures,[c]:f})}};s("provenance",async()=>jn(await r.callTool("catalog_get",{id:i})));let o=Promise.all([At(c=>r.edgesFrom(i,{maxResults:Un,cursor:c})),At(c=>r.whereUsed(i,{maxResults:Un,cursor:c}))]),l=async c=>Ln(rt(c,...await o));s("depends-on",()=>l("depends-on")),s("used-by",()=>l("used-by")),s("downstream",async()=>{let c=await r.lineage(i,{maxDepth:Fn});return e===this.request&&(this.truncated=c.truncated),Mn(c.chain,i)}),s("drivers",async()=>(await r.driverTree(i)).filter(c=>c.formula).map(c=>({id:null,name:c.name,what:c.formula,mono:!0})))}renderRow(e){let r=e.id===null?null:{name:"entity",id:e.id},i=r?a`<a class="name mono" href=${P(r)}
          @click=${s=>B(this,s,r)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"} ${e.unsure?"unsure":""}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line">${i}<span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:d}
    </li>`}renderList(e,r){if(!r.length)return a`<p class="muted">None</p>`;let i=this.expanded.has(e)||r.length<=qn;return a`<ul>${(i?r:r.slice(0,qn)).map(s=>this.renderRow(s))}</ul>
      ${i?d:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${r.length}</button>`}`}renderSection(e,r,i,s){let o=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${r}></erpl-section-label>
      ${o!==void 0?a`<p class="error" role="alert">Could not load: ${o}</p>`:i===void 0?a`<p class="muted">Loading…</p>`:s(i)}
    </section>`}renderRows(e,r){return this.renderSection(e,r,this.loaded[e],i=>this.renderList(e,i))}render(){if(!this.entityId||!this.transport)return d;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,r=>a`<erpl-kv-table .entries=${r}></erpl-kv-table>`)}
      ${this.noLineage?d:a`<section data-section="lineage" ?hidden=${!this.pictured}>
            ${this.pictured?a`<erpl-section-label text="Lineage"></erpl-section-label>`:d}
            <erpl-lineage-graph thumbnail entity-id=${this.entityId} direction="both" depth=${mi}
              .transport=${this.transport}
              @erpl-graph-state=${r=>this.pictured=r.detail==="ready"}
            ></erpl-lineage-graph>
          </section>`}
      ${this.renderRows("depends-on","Depends on")} ${this.renderRows("used-by","Used by")}
      ${this.renderSection("downstream","Downstream",this.loaded.downstream,r=>a`${this.renderList("downstream",r)}
          ${this.truncated?a`<p class="meta">The data flow continues beyond ${Fn} hops.</p>`:d}`)}
      ${e?this.renderRows("drivers","Drivers"):d}`}};M.styles=[T,$`
      :host { display: flex; flex-direction: column; gap: var(--space-sm); min-width: 0; }
      section { --kv-key-width: 88px; padding: var(--space-sm); border: 1px solid var(--line);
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
    `],p([v({attribute:"entity-id"})],M.prototype,"entityId",2),p([v({type:Boolean,attribute:"no-lineage"})],M.prototype,"noLineage",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],M.prototype,"transport",2),p([b()],M.prototype,"loaded",2),p([b()],M.prototype,"failures",2),p([b()],M.prototype,"expanded",2),p([b()],M.prototype,"truncated",2),p([b()],M.prototype,"pictured",2),M=p([C("erpl-entity-rail")],M);var hi=100,gi=50,fi=150,D=class extends w{constructor(){super(...arguments);this.selectedId="";this.domain="";this.query="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.error="";this.searches=0}willUpdate(e){e.has("transport")&&(this.types=void 0,this.listings=new Map,this.loadTree()),e.has("query")&&this.query&&(this.text=this.query.trim()),(e.has("transport")||e.has("domain")||e.has("query"))&&this.text&&this.runSearch()}disconnectedCallback(){super.disconnectedCallback(),clearTimeout(this.timer),this.timer=void 0}async attempt(e){this.error="";try{await e()}catch(r){this.error=r instanceof Error?r.message:String(r)}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[r,i]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=r,this.subtypes=i)})}loadRows(e,r){let i=this.transport;if(i)return this.attempt(async()=>{let s=this.listings.get(e),o=await i.search("",{...r,maxResults:hi,cursor:s?.nextCursor??void 0});i!==this.transport||this.listings.get(e)!==s||(this.listings=new Map(this.listings).set(e,{entities:[...s?.entities??[],...o.hits.map(l=>l.entity)],nextCursor:o.hasMore?o.nextCursor:null}))})}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let r=++this.searches,i=this.transport,s=this.text,o=e?this.hits:null;if(!s||!i){this.hits=null,this.error="";return}await this.attempt(async()=>{let l=await i.search(s,{domain:this.domain||void 0,maxResults:gi,cursor:o?.nextCursor??void 0});r===this.searches&&(this.hits={entities:[...o?.entities??[],...l.hits.map(c=>c.entity)],nextCursor:l.hasMore?l.nextCursor:null})})}onInput(){this.text=this.input.value.trim(),clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),fi)}toggle(e,r){let i=new Set(this.toggled);i.delete(e)||i.add(e),this.toggled=i,r&&i.has(e)&&!this.listings.has(e)&&r()}onKeyDown(e){let r=[...this.renderRoot.querySelectorAll("[data-item]")],i=e.composedPath()[0],s=r.indexOf(i),{key:o}=e;if(o==="ArrowDown")r[Math.min(s+1,r.length-1)]?.focus();else if(o==="ArrowUp"&&s>=0)(r[s-1]??this.input).focus();else if(o==="Enter"&&i===this.input)this.timer!==void 0?this.runSearch():this.hits?.entities[0]&&F(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&i.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&i.getAttribute("aria-expanded")==="true")i.click();else return;e.preventDefault()}renderRow(e,r){let i={name:"entity",id:e.id},s=e.displayName&&e.displayName!==e.technicalName;return a`<a
      class="item row level-${r}"
      data-item
      href=${P(i)}
      aria-current=${e.id===this.selectedId?"page":d}
      @click=${o=>B(this,o,i)}
    >
      <span class="mono">${e.technicalName}</span>
      ${s?a`<span class="meta" title=${e.displayName}>${e.displayName}</span>`:d}
    </a>`}renderMore(e,r){return a`<button class="item more level-${e}" data-item @click=${r}>Show more</button>`}renderNode(e,r,i,s,o,l){return a`<button
      class="item node level-${s}"
      data-item
      aria-expanded=${String(o)}
      @click=${()=>this.toggle(e,l)}
    >
      <span class="name">${r}</span><span class="meta">${i}</span>
    </button>`}renderListing(e,r,i,s){let o=this.listings.get(e);if(!o)return d;let l=s?o.entities.filter(s):o.entities;return a`${l.map(c=>this.renderRow(c,i))}
    ${o.nextCursor!==null?this.renderMore(i,()=>this.loadRows(e,r)):d}`}renderType({domain:e,objectType:r,count:i}){let s=`${e}/${r}`,o=this.toggled.has(s),l={domain:e,objectType:r},c=this.subtypes.filter(f=>f.domain===e&&f.objectType===r),m=i>c.reduce((f,h)=>f+h.count,0),x=m?()=>this.loadRows(s,l):void 0;return a`${this.renderNode(s,r,i,1,o,x)}
    ${o?a`${c.map(f=>{let h=`${s}/${f.objectSubtype}`,y={...l,objectSubtype:f.objectSubtype},k=this.toggled.has(h);return a`${this.renderNode(h,f.objectSubtype,f.count,2,k,()=>this.loadRows(h,y))}
          ${k?this.renderListing(h,y,3):d}`})}
        ${m?this.renderListing(s,l,2,f=>!f.objectSubtype):d}`:d}`}renderTree(){if(!this.types)return d;let e=this.types.filter(r=>!this.domain||r.domain===this.domain);return e.length?[...new Set(e.map(r=>r.domain))].map(r=>{let i=e.filter(l=>l.domain===r),s=!this.toggled.has(r),o=i.reduce((l,c)=>l+c.count,0);return a`${this.renderNode(r,r,o,0,s)}
      ${s?i.map(l=>this.renderType(l)):d}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderHits(e){return e.entities.length?a`${e.entities.map(r=>this.renderRow(r,0))}
    ${e.nextCursor!==null?this.renderMore(0,()=>this.runSearch(!0)):d}`:a`<p class="note">Nothing matches.</p>`}render(){return a`<div class="top">
        <input
          type="search"
          .value=${this.query}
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
            <a href=${P({name:"discover"})} @click=${e=>B(this,e,{name:"discover"})}>All domains</a>
          </div>`:d}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};D.styles=[T,$`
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
      .more { color: var(--primary); }
      .level-1 { padding-left: 20px; }
      .level-2 { padding-left: 32px; }
      .level-3 { padding-left: 44px; }
      .note { padding: var(--space-xs); color: var(--ink-subtle); }
      .error { padding: var(--space-xs); color: var(--danger); overflow-wrap: anywhere; }
    `],p([v({attribute:"selected-id"})],D.prototype,"selectedId",2),p([v()],D.prototype,"domain",2),p([v()],D.prototype,"query",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],D.prototype,"transport",2),p([b()],D.prototype,"types",2),p([b()],D.prototype,"subtypes",2),p([b()],D.prototype,"toggled",2),p([b()],D.prototype,"listings",2),p([b()],D.prototype,"text",2),p([b()],D.prototype,"hits",2),p([b()],D.prototype,"error",2),p([nn("input")],D.prototype,"input",2),D=p([C("erpl-catalog-explorer")],D);var le=class extends w{constructor(){super(...arguments);this.selectedId="";this.domain=""}render(){return a`<erpl-catalog-explorer
        selected-id=${this.selectedId}
        domain=${this.domain}
        .transport=${this.transport}
      ></erpl-catalog-explorer>
      <div class="detail">
        ${this.selectedId?a`<main>
                <erpl-entity-page entity-id=${this.selectedId} .transport=${this.transport}></erpl-entity-page>
              </main>
              <aside>
                <erpl-entity-rail entity-id=${this.selectedId} .transport=${this.transport}></erpl-entity-rail>
              </aside>`:a`<p class="empty">Select an object to see its details.</p>`}
      </div>`}};le.styles=[T,$`
      :host {
        display: grid;
        grid-template-columns: 276px minmax(0, 1fr);
        grid-template-rows: minmax(0, 1fr);
        height: 100%;
        min-height: 0;
      }
      erpl-catalog-explorer { border-right: 1px solid var(--line); min-height: 0; }
      .detail {
        display: grid;
        grid-template-columns: minmax(0, 1fr) 300px;
        grid-template-rows: minmax(0, 1fr);
        min-width: 0;
        min-height: 0;
      }
      main, aside { min-width: 0; overflow: auto; padding: var(--space-page-padding); }
      aside { border-left: 1px solid var(--line); }
      .empty { padding: var(--space-page-padding); color: var(--ink-subtle); }
      /* The rail moves under the page, and the two scroll as one. */
      @media (max-width: 1099px) {
        .detail { display: block; overflow: auto; }
        main, aside { overflow: visible; }
        aside { border-left: 0; border-top: 1px solid var(--line); }
      }
    `],p([v({attribute:"selected-id"})],le.prototype,"selectedId",2),p([v()],le.prototype,"domain",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],le.prototype,"transport",2),le=p([C("erpl-discover")],le);var Hn=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],it=(t,n)=>t<n?-1:t>n?1:0;function zn(t){let n=new Map;for(let e of t){let r=g(e.package_or_infoarea);if(!r)continue;let i=g(e.domain)??"",s=i==="BW",o=g(e.system_sid)??"",l=`${s?"infoarea":"package"} ${o} ${r}`,c=n.get(l)??{key:l,name:r,infoarea:s,sid:o,domains:[],count:0};c.domains.includes(i)||(c.domains=[...c.domains,i].sort(it)),c.count+=1,n.set(l,c)}return[...n.values()].sort((e,r)=>it(e.domains[0],r.domains[0])||it(e.name,r.name)||it(e.sid,r.sid))}function Kn(t){let n=t.next_cursor;return{hits:_(t.hits),next:t.has_more===!0&&typeof n=="number"?n:null}}var Vn=t=>/^[\w./<>-]+$/.test(t)?t:`'${t.replaceAll("'","'\\''")}'`;function Jn(t,n,e){let r=t.infoarea?"--infoarea":"--package";return`erpl-adt catalog build --sid ${Vn(n||"<SID>")} ${r} ${Vn(t.name)} --format ${e}`}var vi=500,z=class extends w{constructor(){super(...arguments);this.error="";this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let r=[],i;do{let s=Kn(await e.callTool("catalog_search",{query:"",max_results:vi,cursor:i}));r.push(...s.hits),i=s.next??void 0}while(i!==void 0&&e===this.transport);e===this.transport&&(this.scopes=zn(r))}catch(r){e===this.transport&&(this.error=r instanceof Error?r.message:String(r))}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,r){let i=new Set(e.map(s=>s.sid)).size>1;return a`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${e.map(s=>a`<label class="scope">
            <input
              type="radio"
              name="scope"
              .value=${s.key}
              .checked=${s.key===r.key}
              @change=${()=>{this.selected=s.key,this.copied="no"}}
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
        ${Hn.map(e=>a`<label class="tile">
            <input
              type="radio"
              name="format"
              .value=${e.key}
              .checked=${e.key===this.format}
              @change=${()=>{this.format=e.key,this.copied="no"}}
            />
            <div class="top"><span class="title">${e.title}</span><erpl-pill>${e.badge}</erpl-pill></div>
            <p class="muted">${e.text}</p>
          </label>`)}
      </div>
    </section>`}renderCommand(e){let r=e.sid||this.typedSid,i=Jn(e,r,this.format),s=this.format==="openmetadata"&&!e.domains.some(o=>o==="DDIC"||o==="CDS");return a`<section>
      <erpl-section-label text="Command"></erpl-section-label>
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
              @input=${o=>{let l=o.target;this.typedSid=l.value.trim().toUpperCase(),this.copied="no"}}
            />
          </div>`}
      <div class="command">
        <code class="mono">${i}</code>
        <button type="button" ?disabled=${!r} @click=${()=>this.copy(i)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:d}
      ${s?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:d}
      <p class="note meta">
        Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let e=this.scopes,r=e?.find(i=>i.key===this.selected)??e?.[0];return a`
      <erpl-page-header title="Export" subtitle="Build a fresh feed from SAP with the command line"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${e&&r?[this.renderScopes(e,r),this.renderFormats(),this.renderCommand(r)]:d}
      ${e&&!r?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:d}
      ${this.transport&&!e&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};z.styles=[T,ne,$`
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
      .scope:has(:checked) { box-shadow: inset 2px 0 0 var(--primary); }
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
      button:hover { background: var(--primary-hover); }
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
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([N({context:O,subscribe:!0}),v({attribute:!1})],z.prototype,"transport",2),p([b()],z.prototype,"scopes",2),p([b()],z.prototype,"error",2),p([b()],z.prototype,"selected",2),p([b()],z.prototype,"format",2),p([b()],z.prototype,"typedSid",2),p([b()],z.prototype,"copied",2),z=p([C("erpl-feed-export")],z);var Ae=(t,n,e=!1)=>n?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${t}</span>`:a`<span class=${e?"mono":""}>${t}</span>`;function Et(t,n){return n==="from"?{id:t.fromId,name:t.fromTechnicalName,type:t.fromObjectType,label:t.fromDisplayName}:{id:t.toId,name:t.toTechnicalName,type:t.toObjectType,label:t.toDisplayName}}var Wn=(t,n)=>t.resolution!==""&&t.resolution!=="resolved"||Et(t,n).name===null;function Gn(t,n,e,r,i){let s=Et(t,n);return{id:t.id,cells:[Ae(s.name??s.id,e,s.name!==null),Ae(s.type??"",e),Ae(s.name===null?"Not in the catalog":s.label??"",e),Ae(r,e)],...s.name===null?{}:{onClick:()=>i(s.id)}}}function Qn(t,n){return{header:["Name","Type","Description","Relationship"],columns:[3,1,4,2],rows:[...t].sort((e,r)=>Ie(e.edge)-Ie(r.edge)).map(({edge:e,side:r})=>{let i=Wn(e,r),s=e.resolution!==""&&e.resolution!=="resolved"?` · ${e.resolution}`:"";return Gn(e,r,i,`${nt(e.kind)}${s}`,n)})}}function Ot(t,n,e,r){let i=l=>Et(l,n).id,s=new Map,o=new Set;for(let l of t){let c=s.get(i(l));(!c||(l.depth??0)<(c.depth??0))&&s.set(i(l),l),Wn(l,n)||o.add(i(l))}return[...s.values()].sort((l,c)=>(l.depth??0)-(c.depth??0)).map(l=>({...Gn(l,n,!o.has(i(l)),e(l.depth??0),r),id:`${n} ${i(l)}`}))}var Yn=t=>({header:["Name","Type","Description","Hops"],columns:[3,1,4,2],rows:t});function Xn(t,n){return Yn(Ot(t,"to",String,n))}function Zn(t,n,e){return Yn([...Ot(t,"from",r=>`${r} up`,e),...Ot(n,"to",r=>`${r} down`,e)])}function er(t){return{header:["Field","Formula"],columns:[1,3],rows:t.map(n=>({id:n.name,cells:[Ae(n.name,!1,!0),Ae(n.formula,!1,!0)]}))}}var Nt={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},lineage:{label:"Lineage",empty:"No data flow is recorded for this entity"},drivers:{label:"Drivers",empty:"No calculated fields"}},Dt=t=>t.out!==null||t.in!==null,bi={graph:"Graph",table:"Table"},tr=t=>t instanceof Error?t.message:String(t),j=class extends w{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.view="";this.direction="both";this.depth=5;this.failure="";this.moreFailure="";this.loadingMore=!1;this.headerRequest=0;this.request=0}get current(){return ie.includes(this.lens)?this.lens:"used-by"}get isFlow(){return this.current==="downstream"||this.current==="lineage"}get shownAs(){return this.view==="table"?"table":"graph"}willUpdate(e){let r=e.has("entityId")||e.has("transport");r&&this.loadEntity(),(r||["lens","direction","depth"].some(i=>e.has(i)))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let r=await this.transport.getEntity(this.entityId);e===this.headerRequest&&(this.entity=r)}catch{}}async fetch(e,r){let i=this.entityId;switch(r){case"used-by":case"depends-on":return{lens:r,...await this.page(e,r)};case"downstream":return{lens:r,lineage:await e.lineage(i,{maxDepth:this.depth})};case"lineage":{let s=c=>this.direction==="both"||this.direction===c?e.lineage(i,{maxDepth:this.depth,...c==="up"&&{direction:c}}):Promise.resolve(null),[o,l]=await Promise.all([s("up"),s("down")]);return{lens:r,up:o,down:l}}case"drivers":return{lens:r,fields:await e.driverTree(i)}}}async page(e,r,i){let s=this.entityId,o={edges:[],hasMore:!1,nextCursor:null},l=(x,f)=>f===null?Promise.resolve(o):x(f),c=i,m=[];do{let[x,f]=await Promise.all([l(h=>e.edgesFrom(s,h===void 0?{}:{cursor:h}),c?.out),l(h=>e.whereUsed(s,h===void 0?{}:{cursor:h}),c?.in)]);c={out:x.nextCursor,in:f.nextCursor},m=rt(r,x.edges,f.edges)}while(!m.length&&Dt(c));return{neighbors:m,next:c}}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,!(!this.transport||!this.entityId))try{let r=await this.fetch(this.transport,this.current);e===this.request&&(this.data=r)}catch(r){e===this.request&&(this.failure=tr(r))}}async loadMore(){let e=this.data;if(!this.transport||!e||!("neighbors"in e)||!Dt(e.next)||this.loadingMore)return;let r=this.request;this.loadingMore=!0,this.moreFailure="";try{let i=await this.page(this.transport,e.lens,e.next);if(r!==this.request)return;this.data={lens:e.lens,neighbors:[...e.neighbors,...i.neighbors],next:i.next}}catch(i){r===this.request&&(this.moreFailure=tr(i))}r===this.request&&(this.loadingMore=!1)}show(e,r=this.view){this.lens=e,this.view=r,F(this,{name:"relate",id:this.entityId,lens:e,...r&&{view:r}})}async onViewKey(e){e.key!=="ArrowRight"&&e.key!=="ArrowLeft"||(e.preventDefault(),e.stopPropagation(),this.show(this.current,this.shownAs==="graph"?"table":"graph"),await this.updateComplete,this.renderRoot.querySelector('.views [aria-selected="true"]')?.focus())}async onTabKey(e){let r=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!r)return;e.preventDefault();let i=ie[(ie.indexOf(this.current)+r+ie.length)%ie.length];this.show(i),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return d;let r={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${P(r)} @click=${i=>B(this,i,r)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){let r=i=>F(this,{name:"entity",id:i});switch(e.lens){case"used-by":case"depends-on":return Qn(e.neighbors,r);case"downstream":return Xn(e.lineage.chain,r);case"lineage":return Zn(e.up?.chain??[],e.down?.chain??[],r);case"drivers":return er(e.fields)}}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:d;let r=this.table(e);return a`
      ${Xe(e.lens,a`<erpl-divided-table .header=${r.header} .columns=${r.columns} .rows=${r.rows}
          empty-text=${Nt[e.lens].empty}></erpl-divided-table>`)}
      ${e.lens==="downstream"&&e.lineage.truncated||e.lens==="lineage"&&(e.up?.truncated||e.down?.truncated)?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:d}
      ${"neighbors"in e&&Dt(e.next)?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:d}
          </div>`:d}
    `}renderViews(){return this.isFlow?a`<div class="views" role="tablist" aria-label="View" @keydown=${this.onViewKey}>
      ${$t.map(e=>a`<button role="tab" aria-selected=${String(e===this.shownAs)}
          tabindex=${e===this.shownAs?"0":"-1"} @click=${()=>this.show(this.current,e)}>
          ${bi[e]}</button>`)}
    </div>`:d}renderPanel(){return!this.isFlow||this.shownAs==="table"?this.renderLens():a`<erpl-lineage-graph entity-id=${this.entityId} depth=${this.depth}
      direction=${this.current==="downstream"?"down":this.direction} .transport=${this.transport}>
      <div slot="fallback">${this.renderLens()}</div>
    </erpl-lineage-graph>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar">
        <div role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
          ${ie.map(r=>a`<button role="tab" aria-selected=${String(r===e)}
              tabindex=${r===e?"0":"-1"} @click=${()=>this.show(r)}>${Nt[r].label}</button>`)}
        </div>
        ${this.renderViews()}
      </div>
      <div role="tabpanel" aria-label=${Nt[e].label}>${this.renderPanel()}</div>
    `}};j.styles=[T,$`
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
    `],p([v({attribute:"entity-id"})],j.prototype,"entityId",2),p([v()],j.prototype,"lens",2),p([v()],j.prototype,"view",2),p([v()],j.prototype,"direction",2),p([v({type:Number})],j.prototype,"depth",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],j.prototype,"transport",2),p([b()],j.prototype,"entity",2),p([b()],j.prototype,"data",2),p([b()],j.prototype,"failure",2),p([b()],j.prototype,"moreFailure",2),p([b()],j.prototype,"loadingMore",2),j=p([C("erpl-relationships")],j);var ir=t=>t.slice(0,16);function yi(t){let[n,e,r]=t.slice(0,10).split("-").map(Number);return!n||!e||!r?ir(t):`${tt(new Date(n,e-1,r),new Date)} ${t.slice(11,16)}`}function nr(t,n){if(t==="ok"||t==="")return d;let e=t.charAt(0).toUpperCase()+t.slice(1);return a`<erpl-pill slot=${n??d} kind="warning">${e}</erpl-pill>`}var rr=t=>t.finishedAt||t.startedAt,ce=class extends w{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[r,i]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:r,runs:i})}catch(r){e===this.transport&&(this.error=r instanceof Error?r.message:String(r))}}renderStrip(e){let r=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${r.map(([i,s,o])=>a`<div class="stat">
          <div class="caps">${i.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${s}</div>
        </div>`)}
    </div>`}renderRuns(e){let r=e.map(i=>({id:i.id,cells:[a`<span class="mono">${ir(rr(i))}</span>`,i.scope,a`<span class="muted">${i.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${xn(i)}</span>${nr(i.status)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[2,3,2,4]}
        .rows=${r}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${yi(rr(e))} · ${e.scope}`:""}>
        ${e?nr(e.status,"pill"):d}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:d}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};ce.styles=[T,ne,$`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([N({context:O,subscribe:!0}),v({attribute:!1})],ce.prototype,"transport",2),p([b()],ce.prototype,"data",2),p([b()],ce.prototype,"error",2),ce=p([C("erpl-sync-status")],ce);var ee=class extends w{constructor(){super();this.route={name:"discover"};this.addEventListener(_t,e=>{e.stopPropagation(),this.router?.navigate(e.detail.route)})}connectedCallback(){super.connectedCallback(),this.router=new Qe,this.route=this.router.route,this.router.subscribe(e=>this.route=e)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <main class=${e?"flush":""}>${this.view(this.route)}</main>`}view(e){switch(e.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${e.name==="entity"?e.id:""}
          domain=${e.name==="discover"&&e.domain||d}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${e.id} lens=${e.lens??"used-by"}
          view=${e.view??""}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${e.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export></erpl-feed-export>`}}};ee.styles=[T,$`
      :host {
        display: grid;
        grid-template-columns: 220px minmax(0, 1fr);
        grid-template-rows: minmax(0, 1fr);
        height: 100vh;
        overflow: hidden;
        background: var(--canvas-bg);
      }
      main { min-width: 0; overflow: auto; padding: var(--space-page-padding); }
      /* Discover draws its columns edge to edge and pads them itself. */
      main.flush { padding: 0; }
    `],p([xt({context:O}),v({attribute:!1})],ee.prototype,"transport",2),p([b()],ee.prototype,"route",2),ee=p([C("erpl-app-shell")],ee);var sr=t=>Object.entries(S(t)??{}).flatMap(([n,e])=>{let r=u(e);return r===null?[]:[[n,r]]});function xi(t){let n=u(t.low),e=u(t.high),r=[n,e].filter(Boolean).join(" – "),i=[u(t.op),r].filter(Boolean).join(" ");return{field:u(t.field)??u(t.name)??"",condition:i&&`${A(t.excluding)?"not ":""}${i}`,selected:A(t.selected)??!1,routine:u(t.routine)}}function or(t){let n=S(t.dtp_settings);return n?{type:u(n.dtp_type),sourceName:u(n.source_name),sourceType:u(n.source_type),sourceSystem:u(n.source_system),targetName:u(n.target_name),targetType:u(n.target_type),updateMode:u(n.request_selection_mode),semanticGroup:J(n.semantic_groups),filterRoutine:u(n.filter_routine),settings:[n.extraction,n.execution,n.runtime,n.error_handling,n.dtp_execution,n.settings].flatMap(sr),flow:_(S(n.definition)?.program_flow).map(e=>u(e.name)??u(e.id)??"").filter(Boolean),filters:_(t.dtp_filters).sort((e,r)=>(R(e.ordinal)??0)-(R(r.ordinal)??0)).map(xi)}:null}var wi={true:"Yes",false:"No"},$i={real_time:"Real-time delta",gen_delta_field:"Generic delta field",gen_delta_type:"Generic delta type",decimal_character:"Decimal character"},_i=t=>t.replace(/^#\/\/\/[^/]*\//,"");function ar(t){let n=S(t.rsds_settings);if(!n)return null;let e=S(n.adapter),r=S(n.delta),i=_(e?.generic_property).map(s=>`${u(s.attribute)}=${u(s.value)??""}`);return{sourceSystem:u(n.source_system),type:u(n.rsds_type),deltaProcess:u(n.delta_process),applicationComponent:u(n.application_component),adapter:e&&([u(e.name)??u(e.kind),...i].filter(Boolean).join(" · ")||null),delta:[r?.properties,r?.generic_delta,r?.conversion].flatMap(sr).filter(([s,o])=>!(s==="delta"&&o===n.delta_process)).map(([s,o])=>[$i[s]??s,wi[o]??_i(o)]),segments:_(n.segments).map(s=>({id:u(s.id)??"",description:u(s.description),psaVersion:u(S(s.technical_segment_info)?.psa_version),dateFrom:u(s.date_from_field),dateTo:u(s.date_to_field),language:u(s.language_field)})),fields:_(t.rsds_fields).map(s=>({name:u(s.name)??"",dataType:u(s.data_type),conversion:u(s.conversion_routine),transfer:A(s.transfer)}))}}var lr=["rows","columns","free"],ki={Equal:"=",NotEqual:"<>",GreaterThan:">",GreaterEqual:">=",LessThan:"<",LessEqual:"<=",TopN:"top",BottomN:"bottom",TopPercent:"top %",BottomPercent:"bottom %"},Le=t=>u(S(t.description)?.value);function Pt(t){return[..._(t.members),..._(t.child_members)].flatMap(n=>[n,...Pt(n)])}function Ci(t){let n=e=>{let r=u(S(t[`${e}_value`])?.value);if(r===null)return null;let i=u(t[`${e}_value_desc`]);return i&&i!==r?`${r} (${i})`:r};return[n("from"),n("to")].filter(Boolean).join(" – ")}function cr(t){let n=u(t.operator)??"Equal",e=Ci(t),r=n==="Between"?"":ki[n]??n;return`${A(t.exclude)?"not ":""}${[r,e].filter(Boolean).join(" ")}`}function Ti(t){return _(S(t.default_values)?.selections).flatMap(e=>_(e.tokens).map(cr))}function Ri(t,n){let e=u(S(t.first_member)?.member),r=R(t.alert_level);return[e&&n.get(e),cr(t),r===null?null:`(alert ${r})`].filter(Boolean).join(" ")}function Si(t,n){return["condition","exception"].flatMap(e=>_(t[`${e}s`]).map((r,i)=>({name:Le(r)??`${e==="condition"?"Condition":"Exception"} ${i+1}`,kind:e,active:A(r.active)??!0,rules:_(r.tokens).map(s=>Ri(s,n))})))}function dr(t){if(!Array.isArray(t.query_components))return null;let n=_(t.query_components).sort((h,y)=>(R(h.ordinal)??0)-(R(y.ordinal)??0)),e=S(n.find(h=>h.role==="component")?.definition)??{},r=S(e.main_component)??{},i=_(e.sub_components),s=h=>u(h.component_type)??"",o=new Map,l=new Map;for(let h of lr)for(let y of _(r[h])){let k=u(y.info_object_name);k&&o.set(`${h}/${k}`,y);for(let E of Pt(y)){let K=u(E.id),te=Le(E);K&&te&&l.set(K,te)}}let c=lr.flatMap(h=>n.filter(y=>y.role===h).map(y=>{let k=u(y.name)??"",E=o.get(`${h}/${k}`),K=E?.kind==="CustomDimension",te=E&&K?Pt(E).map(Le).filter(Boolean).join(", "):"",It=E?Le(E):null;return{axis:h,name:k,structure:K,title:te?[It,te].filter(Boolean).join(": "):It}})),m=n.filter(h=>h.role==="filter"&&u(h.formula)!==null).map(h=>({name:u(h.name)??"",condition:u(h.formula),kind:S(h.attributes)?.usageType==="asFilter"?"Fixed":"Default"})),x=n.filter(h=>s(h)==="VARIABLE").map(h=>{let y=u(h.name)??"",k=i.find(E=>E.technical_name===y)??{};return{name:y,description:Le(k),infoObject:u(k.info_object)??u(S(h.attributes)?.infoObject),type:u(k.type),represents:u(k.represents),inputType:u(k.input_type),processing:u(k.proc_type),defaults:Ti(k)}}),f=n.filter(h=>s(h)==="RESTRICTEDMEASURE"||s(h)==="CALCULATEDMEASURE"||(h.role==="member"||h.role==="definition")&&(s(h)==="selection"||s(h)==="formula")).map(h=>{let y=u(h.formula),k=s(h)==="RESTRICTEDMEASURE"||s(h)==="selection"&&(Array.isArray(h.restrictions)||!!y?.includes(" WHERE ")),E=u(h.exception_aggregation),K=u(h.exception_ref_iobj);return{name:u(h.name)??"",kind:k?"restricted":s(h)==="selection"?"basic":"calculated",definition:y,exception:E&&[E,K].filter(Boolean).join(" by ")}});return{infoProvider:u(e.info_provider),characteristics:c,filters:m,variables:x,keyFigures:f,conditions:Si(r,l)}}function Ai(t){return{periods:R(t.periods),calculationType:u(t.calculation_type),stockKeyfigure:u(t.stock_keyfigure),demandKeyfigure:u(t.demand_keyfigure),timeGranularity:u(t.time_granularity)}}function Oi(t){let n=S(t.infoobject);if(!n)return null;let e=S(n.stock_coverage),r=u(n.iobj_type),i=u(n.inventory_type);return{iobjType:r,aggregation:u(n.aggregation),exceptionAggregation:u(n.exception_aggregation),exceptionRefIobj:u(n.exception_ref_iobj),unitIobj:u(n.unit_iobj),fixedUnit:u(n.fixed_unit),fixedCurrency:u(n.fixed_currency),decimals:R(n.decimals),inventoryType:i,inflowIobj:u(n.inflow_iobj),outflowIobj:u(n.outflow_iobj),valueChangeIobj:u(n.value_change_iobj),stockCoverage:e&&Ai(e),hasMasterData:A(n.has_master_data),hasTexts:A(n.has_texts),textsLanguageDependent:A(n.texts_language_dependent),textsTimeDependent:A(n.texts_time_dependent),hasHierarchies:A(n.has_hierarchies),hierarchyTimeDependency:u(S(n.hierarchy_props)?.time_dependency),compounding:J(_(t.iobj_compounding).map(s=>s.compound_iobj)),attributes:_(t.iobj_attributes).map(s=>({name:u(s.attribute_iobj)??"",type:u(s.attr_type),timeDependent:A(s.time_dependent),navName:u(s.nav_name)})),isKeyFigure:r==="KYF",isNonCumulative:i==="1"||i==="2"}}var pr={activate_data:["Activate data","activateData"],write_changelog:["Write change log","writeChangelog"],unique_records:["Unique data records","uniqueDataRecords"],direct_update:["Direct update","directUpdate"],planning_mode:["Planning mode","planningMode"],is_ncum:["Non-cumulative key figures","isNcum"],snapshot:["Snapshot scenario","snapShotScenario"],cube_delta_only:["Cube delta only","cubeDeltaOnly"]};function Ei(t){let n=S(t.adso_settings);if(!n)return null;let e=new Set(["ncumtim",...Object.values(pr).map(([,s])=>s)]),r=[];for(let[s,[o]]of Object.entries(pr)){let l=A(n[s]);l!==null&&r.push({label:o,value:l?"Yes":"No"})}let i=u(n.ncum_time);i!==null&&r.push({label:"Non-cumulative time characteristic",value:i});for(let[s,o]of Object.entries(S(n.settings)??{})){let l=u(o);!e.has(s)&&l!==null&&r.push({label:s,value:l})}return{modelType:u(n.model_type),rows:r}}function Ni(t){let n={};for(let[e,r]of Object.entries(t)){let i=u(r);i!==null&&(n[e]=i)}return n.join_type===n.joinType&&delete n.join_type,{leftFields:J(t.left_fields),rightFields:J(t.right_fields),properties:n}}function Di(t){return["hcpr_settings","hcpr_nodes","hcpr_inputs","hcpr_mappings"].some(e=>e in t)?{nodes:_(t.hcpr_nodes).map(e=>({name:u(e.node)??"",type:u(e.node_type),isDefault:A(e.is_default)??!1,joins:_(e.joins).map(Ni)})),inputs:_(t.hcpr_inputs).map(e=>({node:u(e.node)??"",input:u(e.input)??"",alias:u(e.alias),provider:u(e.provider),providerType:u(e.provider_type)})),mappings:_(t.hcpr_mappings).map(e=>({node:u(e.node)??"",input:u(e.input)??"",target:u(e.target_field)??"",source:u(e.source_field),constant:typeof e.constant=="string"?e.constant:null,isNull:A(e.is_null)??!1}))}:null}function Pi(t){if(!["trfn_settings","trfn_rules","trfn_routines"].some(r=>r in t))return null;let e=S(t.trfn_settings);return{sourceName:u(e?.source_name),sourceType:u(e?.source_type),targetName:u(e?.target_name),targetType:u(e?.target_type),rules:_(t.trfn_rules).map(r=>({ruleId:u(r.rule_id),groupId:u(r.group_id),ruleType:u(r.rule_type),kind:u(r.kind),sourceFields:J(r.source_fields),targetFields:J(r.target_fields),formula:u(r.formula),constant:u(r.constant),lookupObject:u(r.lookup_object),lookupType:u(r.lookup_type),routineClass:u(r.routine_class),routineMethod:u(r.routine_method)})),routines:_(t.trfn_routines).map(r=>({kind:u(r.kind),className:u(r.class_name),method:u(r.method),field:u(r.field),source:u(r.abap_source)}))}}function ur(t){if(!I(t))return null;let n=J(t.unknown_parts);return{raw:t,infoObject:Oi(t),adso:Ei(t),hcpr:Di(t),trfn:Pi(t),query:dr(t),dtp:or(t),rsds:ar(t),schemaComplete:A(t.schema_complete)??!0,unknownParts:n,unknownPartsTotal:R(t.unknown_parts_total)??n.length}}function ji(t){let n=S(t?.exception_aggregation),e=u(n?.type);if(!n||e===null)return null;let r=J(n.ref_characteristics),i=r.length?r.join(", "):u(n.ref_characteristic);return i===null?e:`${e} by ${i}`}function Bi(t){let n=S(t.annotations);return{name:g(t.name)??"",dataType:g(t.data_type),role:g(t.role),description:g(t.description),length:R(t.length),decimals:R(t.decimals),aggregation:g(t.aggregation),unit:g(t.unit),formula:g(t.formula),isKey:A(t.is_key)??!1,checkTable:g(t.check_table),fixedValues:Array.isArray(t.fixed_values)?t.fixed_values:null,sourceExpression:g(t.source_expression),annotations:Array.isArray(t.annotations)?t.annotations:null,notes:n,exceptionAggregation:ji(n),nonCumulative:n?.non_cumulative===!0}}function st(t){let n=g(t.biz_curated_by),e=g(t.biz_curated_at);return{id:g(t.id)??"",domain:g(t.domain)??"",objectType:g(t.object_type)??"",objectSubtype:g(t.object_subtype),technicalName:g(t.technical_name)??"",displayName:g(t.display_name)??"",packageOrInfoarea:g(t.package_or_infoarea),bizDefinition:g(t.biz_definition),bizOwner:g(t.biz_owner),bizLob:g(t.biz_lob),bizConfidentiality:g(t.biz_confidentiality),bizCuratedBy:n,bizCuratedAt:e,extractedAt:g(t.extracted_at),changedAt:g(t.changed_at),sourceTable:g(t.source_table),fields:_(t.fields).map(Bi),bw:ur(t.bw),isCurated:n!==null||e!==null}}function mr(t){return{hits:_(t.hits).map(n=>({entity:st(n),score:typeof n.score=="number"?n.score:0})),hasMore:A(t.has_more)??!1,nextCursor:R(t.next_cursor)}}function hr(t){return{id:g(t.id)??"",fromId:g(t.from_id)??"",toId:g(t.to_id)??"",kind:g(t.kind)??"",resolution:g(t.resolution)??"",detail:S(t.detail),depth:R(t.depth),fromTechnicalName:g(t.from_technical_name),fromObjectType:g(t.from_object_type),fromDisplayName:g(t.from_display_name),toTechnicalName:g(t.to_technical_name),toObjectType:g(t.to_object_type),toDisplayName:g(t.to_display_name)}}function jt(t){return{edges:_(t.edges).map(hr),hasMore:A(t.has_more)??!1,nextCursor:R(t.next_cursor)}}function gr(t){return{chain:_(t.chain).map(hr),truncated:A(t.truncated)??!1,truncatedBy:g(t.truncated_by)}}function fr(t){return _(t.fields).map(n=>({name:g(n.name)??"",formula:g(n.formula)??""}))}function Ii(t){return{id:g(t.id)??"",startedAt:g(t.started_at)??"",finishedAt:g(t.finished_at)??"",mode:g(t.mode)??"",scope:g(t.scope)??"",added:R(t.added)??0,changed:R(t.changed)??0,removed:R(t.removed)??0,unchanged:R(t.unchanged)??0,status:g(t.status)??""}}function vr(t){return _(t.runs).map(Ii)}function br(t){let n=S(t.cache_last_run);return{entityCount:R(t.entity_count)??0,fieldCount:R(t.field_count)??0,edgeCount:R(t.edge_count)??0,unresolvedEdgeCount:R(t.unresolved_edge_count)??0,curatedEntityCount:R(t.curated_entity_count)??0,schemaVersion:R(t.schema_version)??0,cacheSyncedAt:g(t.cache_synced_at),cacheLastRun:n&&{finishedAt:g(n.finished_at)??"",scope:g(n.scope)??"",status:g(n.status)??""}}}function yr(t){return{domain:g(t.domain)??"",objectType:g(t.object_type)??"",count:R(t.count)??0}}function xr(t){return _(t.types).map(yr)}function wr(t){return _(t.subtypes).map(n=>({...yr(n),objectSubtype:g(n.object_subtype)??""}))}function $r(t){return{svg:g(t.svg),renderer:g(t.renderer)??"none",reason:g(t.reason),nodes:_(t.nodes).map(n=>({id:g(n.id)??"",technicalName:g(n.technical_name)??"",objectType:g(n.object_type)??"",displayName:g(n.display_name)??"",depth:R(n.depth)??0})),edges:_(t.edges).map(n=>({fromId:g(n.from_id)??"",toId:g(n.to_id)??"",kind:g(n.kind)??""})),truncated:A(t.truncated)??!1}}var U=class extends Error{constructor(e,r,i){super(r);this.kind=e;this.name="CatalogError";this.code=i}};function _r(t){if(t instanceof U)return t;let n=t instanceof Error?t.message:String(t);return new U("transport",n)}var Li=t=>Object.fromEntries(Object.entries(t).filter(([,n])=>n!==void 0));function Mi(t){let n=Array.isArray(t.content)?t.content[0]:void 0,e=I(n)&&typeof n.text=="string"?n.text:"The tool failed";try{let r=JSON.parse(e),i=I(r)&&I(r.error)?r.error:r;if(I(i)&&typeof i.message=="string")return new U("tool",i.message)}catch{}return new U("tool",e)}function Ui(t){if(!I(t))throw new U("protocol","Empty response from the MCP server");if(t.isError===!0)throw Mi(t);if(I(t.structuredContent))return t.structuredContent;let n=Array.isArray(t.content)?t.content[0]:void 0;if(I(n)&&typeof n.text=="string"){try{let e=JSON.parse(n.text);if(I(e))return e}catch{}throw new U("protocol","The tool returned no JSON object")}throw new U("protocol","The tool returned no content")}var ot=class{async callTool(n,e={}){return Ui(await this.toolsCall(n,Li(e)))}async search(n,e={}){return mr(await this.callTool("catalog_search",{query:n,mode:e.mode,max_results:e.maxResults,cursor:e.cursor,domain:e.domain,object_type:e.objectType,subtype:e.objectSubtype,curated_only:e.curatedOnly}))}async getEntity(n){try{return st(await this.callTool("catalog_get",{id:n}))}catch(e){if(e instanceof U&&e.message.startsWith("No entity with id"))return null;throw e}}async whereUsed(n,e={}){let r={id:n,max_results:e.maxResults,cursor:e.cursor};return jt(await this.callTool("catalog_where_used",r))}async edgesFrom(n,e={}){return jt(await this.callTool("catalog_edges",{id:n,kinds:e.kinds?.length?e.kinds:void 0,max_results:e.maxResults,cursor:e.cursor}))}async lineage(n,e={}){let r={id:n,max_depth:e.maxDepth,direction:e.direction};return gr(await this.callTool("catalog_lineage",r))}async lineageDiagram(n,e={}){let{direction:r,maxDepth:i,variant:s}=e,o={id:n,direction:r,max_depth:i,variant:s};return $r(await this.callTool("catalog_lineage_diagram",o))}async driverTree(n){return fr(await this.callTool("catalog_driver_tree",{id:n}))}async syncStatus(n={}){let e={max_results:n.maxResults};return vr(await this.callTool("catalog_sync_status",e))}async stats(){return br(await this.callTool("catalog_stats"))}async objectTypes(n){let e={query:n||void 0};return xr(await this.callTool("catalog_object_types",e))}async objectSubtypes(n){let e={query:n||void 0};return wr(await this.callTool("catalog_object_subtypes",e))}async annotate(n,e){let{definition:r,owner:i,lob:s,confidentiality:o}=e;await this.callTool("catalog_annotate",{id:n,definition:r,owner:i,lob:s,confidentiality:o})}};function Fi(){let t=globalThis,n=t.__TAURI__?.core?.invoke??t.__ERPL_MOCK_TAURI__?.invoke;if(!n)throw new U("transport","window.__TAURI__.core.invoke is not available");return n}var at=class extends ot{constructor(n={}){super(),this.invoke=n.invoke??Fi()}async toolsCall(n,e){try{return await this.invoke("mcp_call_cmd",{method:"tools/call",params:{name:n,arguments:e}})}catch(r){throw _r(r)}}};var qi="erpl-adt://status-changed";function lt(){let t=globalThis,n=t.__TAURI__??t.__ERPL_MOCK_TAURI__,e=n?.core?.invoke??n?.invoke;if(!e)throw new Error("This page only works inside the erpl-adt Catalog app.");return{invoke:e,listen:n?.event?.listen??n?.listen}}var Vi={stopped:"Stopped",starting:"Starting",running:"Running",error:"Error"},Bt=t=>t instanceof Error?t.message:String(t),de=class extends w{constructor(){super(...arguments);this.failure="";this.copied=!1}connectedCallback(){super.connectedCallback(),this.follow()}disconnectedCallback(){this.unlisten?.(),this.unlisten=void 0,super.disconnectedCallback()}async follow(){try{let{invoke:e,listen:r}=lt(),i=!1;this.unlisten=await r?.(qi,o=>{i=!0,this.show(o.payload)});let s=await e("get_status_cmd");i||this.show(s)}catch(e){this.failure=Bt(e)}}show(e){if(e.state!=="running")this.shell=void 0;else if(!this.shell||this.shown!==(e.catalog_path??"")){let r=e.catalog_path??"";this.shown!==void 0&&this.shown!==r&&history.replaceState(null,"","/"),this.shown=r,this.shell=new ee,this.shell.transport=new at({invoke:lt().invoke})}e.catalog_path!==this.status?.catalog_path&&(this.copied=!1),this.status=e}async open(e){this.failure="";try{let{invoke:r}=lt(),i=e??await r("pick_catalog_cmd");i&&this.show(await r("open_catalog_cmd",{path:i}))}catch(r){this.failure=Bt(r)}}async copyConfig(){this.failure="";try{await lt().invoke("copy_claude_config_cmd"),this.copied=!0}catch(e){this.failure=Bt(e)}}openButton(){return a`<button type="button" @click=${()=>this.open()}>Open catalog…</button>`}panel(e){if(!e)return a`<div class="panel"></div>`;if(e.state==="starting")return a`<div class="panel"><p class="muted">Opening ${e.catalog_name??"the catalog"}…</p></div>`;let r=e.state==="error",i=e.catalog_path;return a`<div class="panel">
      <h1>${r?"The catalog is not available":"No catalog open"}</h1>
      <p class="muted">
        ${r?e.error:a`Choose a <span class="mono">.duckdb</span> file written by <span class="mono">erpl-adt catalog sync</span>.`}
      </p>
      ${r&&i?a`<button type="button" @click=${()=>this.open(i)}>Try again</button>`:d}
      ${this.openButton()}
    </div>`}footer(e){if(!e)return a`<footer><span class="failure" role="alert">${this.failure}</span></footer>`;let r=e.object_count,i=e.mode==="attach"?"Attached server":e.catalog_name;return a`<footer>
      <span class="state" data-state=${e.state} role="status">${Vi[e.state]}</span>
      ${i?a`<span class="catalog" title=${e.catalog_path??d}>${i}</span>`:d}
      ${e.sid?a`<span>${e.sid}</span>`:d}
      ${r==null?d:a`<span>${r} ${r===1?"object":"objects"}</span>`}
      ${this.failure?a`<span class="failure" role="alert" title=${this.failure}>${this.failure}</span>`:d}
      <span class="actions">
        ${this.openButton()}
        ${e.mode==="spawn"&&e.catalog_path?a`<button type="button" @click=${()=>this.copyConfig()}>${this.copied?"Copied":"Copy Claude config"}</button>`:d}
      </span>
    </footer>`}render(){return a`${this.shell??this.panel(this.status)}${this.footer(this.status)}`}};de.styles=[T,$`
      :host {
        display: grid;
        grid-template-rows: minmax(0, 1fr) auto;
        height: 100vh;
        background: var(--canvas-bg);
        color: var(--ink);
      }
      erpl-app-shell { height: 100%; }
      .panel { align-self: center; justify-self: center; max-width: 32rem; padding: var(--space-xl); text-align: center; }
      .panel h1 { margin: 0 0 var(--space-xs); font-size: var(--text-page-title-size); }
      .panel p { margin: 0 0 var(--space-md); overflow-wrap: anywhere; }
      footer {
        display: flex;
        align-items: center;
        gap: var(--space-sm);
        padding: var(--space-xxs) var(--space-md);
        background: var(--sidebar-bg);
        border-top: 1px solid var(--line);
        font-size: var(--text-meta-size);
        font-variant-numeric: tabular-nums;
        color: var(--ink-subtle-on-sidebar);
        white-space: nowrap;
      }
      .state { display: flex; align-items: center; gap: var(--space-xs); }
      .state::before { content: ''; width: 8px; height: 8px; border-radius: 50%; background: var(--line-strong); }
      .state[data-state="running"]::before { background: var(--primary); }
      .state[data-state="starting"]::before { background: var(--warning-dot); }
      .state[data-state="error"]::before { background: var(--danger); }
      .catalog { overflow: hidden; text-overflow: ellipsis; color: var(--ink); font-weight: 600; }
      .failure { overflow: hidden; text-overflow: ellipsis; color: var(--danger); }
      .actions { display: flex; gap: var(--space-xs); margin-left: auto; }
      button {
        padding: 3px var(--space-sm);
        border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm);
        background: var(--canvas-bg);
        color: var(--ink);
        font: inherit;
        cursor: pointer;
      }
      button:hover { border-color: var(--primary); color: var(--primary); }
      .panel button { padding: 6px var(--space-md); background: var(--primary); border-color: var(--primary); color: var(--on-primary); font-weight: 600; }
    `],p([b()],de.prototype,"status",2),p([b()],de.prototype,"failure",2),p([b()],de.prototype,"copied",2),de=p([C("erpl-desktop")],de);export{de as ErplDesktop};
