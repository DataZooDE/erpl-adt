var rr=Object.defineProperty;var sr=Object.getOwnPropertyDescriptor;var d=(s,e,t,r)=>{for(var i=r>1?void 0:r?sr(e,t):e,n=s.length-1,o;n>=0;n--)(o=s[n])&&(i=(r?o(e,t,i):o(i))||i);return r&&i&&rr(e,t,i),i};var yt=globalThis,xt=yt.ShadowRoot&&(yt.ShadyCSS===void 0||yt.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,Dt=Symbol(),oe=new WeakMap,ut=class{constructor(e,t,r){if(this._$cssResult$=!0,r!==Dt)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=e,this.t=t}get styleSheet(){let e=this.o,t=this.t;if(xt&&e===void 0){let r=t!==void 0&&t.length===1;r&&(e=oe.get(t)),e===void 0&&((this.o=e=new CSSStyleSheet).replaceSync(this.cssText),r&&oe.set(t,e))}return e}toString(){return this.cssText}},ae=s=>new ut(typeof s=="string"?s:s+"",void 0,Dt),b=(s,...e)=>{let t=s.length===1?s[0]:e.reduce((r,i,n)=>r+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(i)+s[n+1],s[0]);return new ut(t,s,Dt)},le=(s,e)=>{if(xt)s.adoptedStyleSheets=e.map(t=>t instanceof CSSStyleSheet?t:t.styleSheet);else for(let t of e){let r=document.createElement("style"),i=yt.litNonce;i!==void 0&&r.setAttribute("nonce",i),r.textContent=t.cssText,s.appendChild(r)}},Ut=xt?s=>s:s=>s instanceof CSSStyleSheet?(e=>{let t="";for(let r of e.cssRules)t+=r.cssText;return ae(t)})(s):s;var{is:ir,defineProperty:nr,getOwnPropertyDescriptor:or,getOwnPropertyNames:ar,getOwnPropertySymbols:lr,getPrototypeOf:cr}=Object,$t=globalThis,ce=$t.trustedTypes,pr=ce?ce.emptyScript:"",dr=$t.reactiveElementPolyfillSupport,ht=(s,e)=>s,mt={toAttribute(s,e){switch(e){case Boolean:s=s?pr:null;break;case Object:case Array:s=s==null?s:JSON.stringify(s)}return s},fromAttribute(s,e){let t=s;switch(e){case Boolean:t=s!==null;break;case Number:t=s===null?null:Number(s);break;case Object:case Array:try{t=JSON.parse(s)}catch{t=null}}return t}},wt=(s,e)=>!ir(s,e),pe={attribute:!0,type:String,converter:mt,reflect:!1,useDefault:!1,hasChanged:wt};Symbol.metadata??=Symbol("metadata"),$t.litPropertyMetadata??=new WeakMap;var L=class extends HTMLElement{static addInitializer(e){this._$Ei(),(this.l??=[]).push(e)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(e,t=pe){if(t.state&&(t.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(e)&&((t=Object.create(t)).wrapped=!0),this.elementProperties.set(e,t),!t.noAccessor){let r=Symbol(),i=this.getPropertyDescriptor(e,r,t);i!==void 0&&nr(this.prototype,e,i)}}static getPropertyDescriptor(e,t,r){let{get:i,set:n}=or(this.prototype,e)??{get(){return this[t]},set(o){this[t]=o}};return{get:i,set(o){let c=i?.call(this);n?.call(this,o),this.requestUpdate(e,c,r)},configurable:!0,enumerable:!0}}static getPropertyOptions(e){return this.elementProperties.get(e)??pe}static _$Ei(){if(this.hasOwnProperty(ht("elementProperties")))return;let e=cr(this);e.finalize(),e.l!==void 0&&(this.l=[...e.l]),this.elementProperties=new Map(e.elementProperties)}static finalize(){if(this.hasOwnProperty(ht("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(ht("properties"))){let t=this.properties,r=[...ar(t),...lr(t)];for(let i of r)this.createProperty(i,t[i])}let e=this[Symbol.metadata];if(e!==null){let t=litPropertyMetadata.get(e);if(t!==void 0)for(let[r,i]of t)this.elementProperties.set(r,i)}this._$Eh=new Map;for(let[t,r]of this.elementProperties){let i=this._$Eu(t,r);i!==void 0&&this._$Eh.set(i,t)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(e){let t=[];if(Array.isArray(e)){let r=new Set(e.flat(1/0).reverse());for(let i of r)t.unshift(Ut(i))}else e!==void 0&&t.push(Ut(e));return t}static _$Eu(e,t){let r=t.attribute;return r===!1?void 0:typeof r=="string"?r:typeof e=="string"?e.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(e=>this.enableUpdating=e),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(e=>e(this))}addController(e){(this._$EO??=new Set).add(e),this.renderRoot!==void 0&&this.isConnected&&e.hostConnected?.()}removeController(e){this._$EO?.delete(e)}_$E_(){let e=new Map,t=this.constructor.elementProperties;for(let r of t.keys())this.hasOwnProperty(r)&&(e.set(r,this[r]),delete this[r]);e.size>0&&(this._$Ep=e)}createRenderRoot(){let e=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return le(e,this.constructor.elementStyles),e}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(e=>e.hostConnected?.())}enableUpdating(e){}disconnectedCallback(){this._$EO?.forEach(e=>e.hostDisconnected?.())}attributeChangedCallback(e,t,r){this._$AK(e,r)}_$ET(e,t){let r=this.constructor.elementProperties.get(e),i=this.constructor._$Eu(e,r);if(i!==void 0&&r.reflect===!0){let n=(r.converter?.toAttribute!==void 0?r.converter:mt).toAttribute(t,r.type);this._$Em=e,n==null?this.removeAttribute(i):this.setAttribute(i,n),this._$Em=null}}_$AK(e,t){let r=this.constructor,i=r._$Eh.get(e);if(i!==void 0&&this._$Em!==i){let n=r.getPropertyOptions(i),o=typeof n.converter=="function"?{fromAttribute:n.converter}:n.converter?.fromAttribute!==void 0?n.converter:mt;this._$Em=i;let c=o.fromAttribute(t,n.type);this[i]=c??this._$Ej?.get(i)??c,this._$Em=null}}requestUpdate(e,t,r,i=!1,n){if(e!==void 0){let o=this.constructor;if(i===!1&&(n=this[e]),r??=o.getPropertyOptions(e),!((r.hasChanged??wt)(n,t)||r.useDefault&&r.reflect&&n===this._$Ej?.get(e)&&!this.hasAttribute(o._$Eu(e,r))))return;this.C(e,t,r)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(e,t,{useDefault:r,reflect:i,wrapped:n},o){r&&!(this._$Ej??=new Map).has(e)&&(this._$Ej.set(e,o??t??this[e]),n!==!0||o!==void 0)||(this._$AL.has(e)||(this.hasUpdated||r||(t=void 0),this._$AL.set(e,t)),i===!0&&this._$Em!==e&&(this._$Eq??=new Set).add(e))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(t){Promise.reject(t)}let e=this.scheduleUpdate();return e!=null&&await e,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[i,n]of this._$Ep)this[i]=n;this._$Ep=void 0}let r=this.constructor.elementProperties;if(r.size>0)for(let[i,n]of r){let{wrapped:o}=n,c=this[i];o!==!0||this._$AL.has(i)||c===void 0||this.C(i,void 0,n,c)}}let e=!1,t=this._$AL;try{e=this.shouldUpdate(t),e?(this.willUpdate(t),this._$EO?.forEach(r=>r.hostUpdate?.()),this.update(t)):this._$EM()}catch(r){throw e=!1,this._$EM(),r}e&&this._$AE(t)}willUpdate(e){}_$AE(e){this._$EO?.forEach(t=>t.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(e)),this.updated(e)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(e){return!0}update(e){this._$Eq&&=this._$Eq.forEach(t=>this._$ET(t,this[t])),this._$EM()}updated(e){}firstUpdated(e){}};L.elementStyles=[],L.shadowRootOptions={mode:"open"},L[ht("elementProperties")]=new Map,L[ht("finalized")]=new Map,dr?.({ReactiveElement:L}),($t.reactiveElementVersions??=[]).push("2.1.2");var qt=globalThis,de=s=>s,kt=qt.trustedTypes,ue=kt?kt.createPolicy("lit-html",{createHTML:s=>s}):void 0,Ht="$lit$",I=`lit$${Math.random().toFixed(9).slice(2)}$`,zt="?"+I,ur=`<${zt}>`,G=document,vt=()=>G.createComment(""),gt=s=>s===null||typeof s!="object"&&typeof s!="function",Vt=Array.isArray,be=s=>Vt(s)||typeof s?.[Symbol.iterator]=="function",Bt=`[ 	
\f\r]`,ft=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,he=/-->/g,me=/>/g,J=RegExp(`>|${Bt}(?:([^\\s"'>=/]+)(${Bt}*=${Bt}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),fe=/'/g,ve=/"/g,ye=/^(?:script|style|textarea|title)$/i,Ft=s=>(e,...t)=>({_$litType$:s,strings:e,values:t}),a=Ft(1),Kt=Ft(2),Fr=Ft(3),S=Symbol.for("lit-noChange"),p=Symbol.for("lit-nothing"),ge=new WeakMap,Y=G.createTreeWalker(G,129);function xe(s,e){if(!Vt(s)||!s.hasOwnProperty("raw"))throw Error("invalid template strings array");return ue!==void 0?ue.createHTML(e):e}var $e=(s,e)=>{let t=s.length-1,r=[],i,n=e===2?"<svg>":e===3?"<math>":"",o=ft;for(let c=0;c<t;c++){let l=s[c],h,w,u=-1,g=0;for(;g<l.length&&(o.lastIndex=g,w=o.exec(l),w!==null);)g=o.lastIndex,o===ft?w[1]==="!--"?o=he:w[1]!==void 0?o=me:w[2]!==void 0?(ye.test(w[2])&&(i=RegExp("</"+w[2],"g")),o=J):w[3]!==void 0&&(o=J):o===J?w[0]===">"?(o=i??ft,u=-1):w[1]===void 0?u=-2:(u=o.lastIndex-w[2].length,h=w[1],o=w[3]===void 0?J:w[3]==='"'?ve:fe):o===ve||o===fe?o=J:o===he||o===me?o=ft:(o=J,i=void 0);let $=o===J&&s[c+1].startsWith("/>")?" ":"";n+=o===ft?l+ur:u>=0?(r.push(h),l.slice(0,u)+Ht+l.slice(u)+I+$):l+I+(u===-2?c:$)}return[xe(s,n+(s[t]||"<?>")+(e===2?"</svg>":e===3?"</math>":"")),r]},bt=class s{constructor({strings:e,_$litType$:t},r){let i;this.parts=[];let n=0,o=0,c=e.length-1,l=this.parts,[h,w]=$e(e,t);if(this.el=s.createElement(h,r),Y.currentNode=this.el.content,t===2||t===3){let u=this.el.content.firstChild;u.replaceWith(...u.childNodes)}for(;(i=Y.nextNode())!==null&&l.length<c;){if(i.nodeType===1){if(i.hasAttributes())for(let u of i.getAttributeNames())if(u.endsWith(Ht)){let g=w[o++],$=i.getAttribute(u).split(I),C=/([.?@])?(.*)/.exec(g);l.push({type:1,index:n,name:C[2],strings:$,ctor:C[1]==="."?_t:C[1]==="?"?At:C[1]==="@"?St:X}),i.removeAttribute(u)}else u.startsWith(I)&&(l.push({type:6,index:n}),i.removeAttribute(u));if(ye.test(i.tagName)){let u=i.textContent.split(I),g=u.length-1;if(g>0){i.textContent=kt?kt.emptyScript:"";for(let $=0;$<g;$++)i.append(u[$],vt()),Y.nextNode(),l.push({type:2,index:++n});i.append(u[g],vt())}}}else if(i.nodeType===8)if(i.data===zt)l.push({type:2,index:n});else{let u=-1;for(;(u=i.data.indexOf(I,u+1))!==-1;)l.push({type:7,index:n}),u+=I.length-1}n++}}static createElement(e,t){let r=G.createElement("template");return r.innerHTML=e,r}};function Q(s,e,t=s,r){if(e===S)return e;let i=r!==void 0?t._$Co?.[r]:t._$Cl,n=gt(e)?void 0:e._$litDirective$;return i?.constructor!==n&&(i?._$AO?.(!1),n===void 0?i=void 0:(i=new n(s),i._$AT(s,t,r)),r!==void 0?(t._$Co??=[])[r]=i:t._$Cl=i),i!==void 0&&(e=Q(s,i._$AS(s,e.values),i,r)),e}var Ct=class{constructor(e,t){this._$AV=[],this._$AN=void 0,this._$AD=e,this._$AM=t}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(e){let{el:{content:t},parts:r}=this._$AD,i=(e?.creationScope??G).importNode(t,!0);Y.currentNode=i;let n=Y.nextNode(),o=0,c=0,l=r[0];for(;l!==void 0;){if(o===l.index){let h;l.type===2?h=new it(n,n.nextSibling,this,e):l.type===1?h=new l.ctor(n,l.name,l.strings,this,e):l.type===6&&(h=new Tt(n,this,e)),this._$AV.push(h),l=r[++c]}o!==l?.index&&(n=Y.nextNode(),o++)}return Y.currentNode=G,i}p(e){let t=0;for(let r of this._$AV)r!==void 0&&(r.strings!==void 0?(r._$AI(e,r,t),t+=r.strings.length-2):r._$AI(e[t])),t++}},it=class s{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(e,t,r,i){this.type=2,this._$AH=p,this._$AN=void 0,this._$AA=e,this._$AB=t,this._$AM=r,this.options=i,this._$Cv=i?.isConnected??!0}get parentNode(){let e=this._$AA.parentNode,t=this._$AM;return t!==void 0&&e?.nodeType===11&&(e=t.parentNode),e}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(e,t=this){e=Q(this,e,t),gt(e)?e===p||e==null||e===""?(this._$AH!==p&&this._$AR(),this._$AH=p):e!==this._$AH&&e!==S&&this._(e):e._$litType$!==void 0?this.$(e):e.nodeType!==void 0?this.T(e):be(e)?this.k(e):this._(e)}O(e){return this._$AA.parentNode.insertBefore(e,this._$AB)}T(e){this._$AH!==e&&(this._$AR(),this._$AH=this.O(e))}_(e){this._$AH!==p&&gt(this._$AH)?this._$AA.nextSibling.data=e:this.T(G.createTextNode(e)),this._$AH=e}$(e){let{values:t,_$litType$:r}=e,i=typeof r=="number"?this._$AC(e):(r.el===void 0&&(r.el=bt.createElement(xe(r.h,r.h[0]),this.options)),r);if(this._$AH?._$AD===i)this._$AH.p(t);else{let n=new Ct(i,this),o=n.u(this.options);n.p(t),this.T(o),this._$AH=n}}_$AC(e){let t=ge.get(e.strings);return t===void 0&&ge.set(e.strings,t=new bt(e)),t}k(e){Vt(this._$AH)||(this._$AH=[],this._$AR());let t=this._$AH,r,i=0;for(let n of e)i===t.length?t.push(r=new s(this.O(vt()),this.O(vt()),this,this.options)):r=t[i],r._$AI(n),i++;i<t.length&&(this._$AR(r&&r._$AB.nextSibling,i),t.length=i)}_$AR(e=this._$AA.nextSibling,t){for(this._$AP?.(!1,!0,t);e!==this._$AB;){let r=de(e).nextSibling;de(e).remove(),e=r}}setConnected(e){this._$AM===void 0&&(this._$Cv=e,this._$AP?.(e))}},X=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(e,t,r,i,n){this.type=1,this._$AH=p,this._$AN=void 0,this.element=e,this.name=t,this._$AM=i,this.options=n,r.length>2||r[0]!==""||r[1]!==""?(this._$AH=Array(r.length-1).fill(new String),this.strings=r):this._$AH=p}_$AI(e,t=this,r,i){let n=this.strings,o=!1;if(n===void 0)e=Q(this,e,t,0),o=!gt(e)||e!==this._$AH&&e!==S,o&&(this._$AH=e);else{let c=e,l,h;for(e=n[0],l=0;l<n.length-1;l++)h=Q(this,c[r+l],t,l),h===S&&(h=this._$AH[l]),o||=!gt(h)||h!==this._$AH[l],h===p?e=p:e!==p&&(e+=(h??"")+n[l+1]),this._$AH[l]=h}o&&!i&&this.j(e)}j(e){e===p?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,e??"")}},_t=class extends X{constructor(){super(...arguments),this.type=3}j(e){this.element[this.name]=e===p?void 0:e}},At=class extends X{constructor(){super(...arguments),this.type=4}j(e){this.element.toggleAttribute(this.name,!!e&&e!==p)}},St=class extends X{constructor(e,t,r,i,n){super(e,t,r,i,n),this.type=5}_$AI(e,t=this){if((e=Q(this,e,t,0)??p)===S)return;let r=this._$AH,i=e===p&&r!==p||e.capture!==r.capture||e.once!==r.once||e.passive!==r.passive,n=e!==p&&(r===p||i);i&&this.element.removeEventListener(this.name,this,r),n&&this.element.addEventListener(this.name,this,e),this._$AH=e}handleEvent(e){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,e):this._$AH.handleEvent(e)}},Tt=class{constructor(e,t,r){this.element=e,this.type=6,this._$AN=void 0,this._$AM=t,this.options=r}get _$AU(){return this._$AM._$AU}_$AI(e){Q(this,e)}},we={M:Ht,P:I,A:zt,C:1,L:$e,R:Ct,D:be,V:Q,I:it,H:X,N:At,U:St,B:_t,F:Tt},hr=qt.litHtmlPolyfillSupport;hr?.(bt,it),(qt.litHtmlVersions??=[]).push("3.3.3");var ke=(s,e,t)=>{let r=t?.renderBefore??e,i=r._$litPart$;if(i===void 0){let n=t?.renderBefore??null;r._$litPart$=i=new it(e.insertBefore(vt(),n),n,void 0,t??{})}return i._$AI(s),i};var Wt=globalThis,v=class extends L{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let e=super.createRenderRoot();return this.renderOptions.renderBefore??=e.firstChild,e}update(e){let t=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(e),this._$Do=ke(t,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return S}};v._$litElement$=!0,v.finalized=!0,Wt.litElementHydrateSupport?.({LitElement:v});var mr=Wt.litElementPolyfillSupport;mr?.({LitElement:v});(Wt.litElementVersions??=[]).push("4.2.2");var y=s=>(e,t)=>{t!==void 0?t.addInitializer(()=>{customElements.define(s,e)}):customElements.define(s,e)};var fr={attribute:!0,type:String,converter:mt,reflect:!1,hasChanged:wt},vr=(s=fr,e,t)=>{let{kind:r,metadata:i}=t,n=globalThis.litPropertyMetadata.get(i);if(n===void 0&&globalThis.litPropertyMetadata.set(i,n=new Map),r==="setter"&&((s=Object.create(s)).wrapped=!0),n.set(t.name,s),r==="accessor"){let{name:o}=t;return{set(c){let l=e.get.call(this);e.set.call(this,c),this.requestUpdate(o,l,s,!0,c)},init(c){return c!==void 0&&this.C(o,void 0,s,c),c}}}if(r==="setter"){let{name:o}=t;return function(c){let l=this[o];e.call(this,c),this.requestUpdate(o,l,s,!0,c)}}throw Error("Unsupported decorator location: "+r)};function m(s){return(e,t)=>typeof t=="object"?vr(s,e,t):((r,i,n)=>{let o=i.hasOwnProperty(n);return i.constructor.createProperty(n,r),o?Object.getOwnPropertyDescriptor(i,n):void 0})(s,e,t)}function f(s){return m({...s,state:!0,attribute:!1})}var Z=(s,e,t)=>(t.configurable=!0,t.enumerable=!0,Reflect.decorate&&typeof e!="object"&&Object.defineProperty(s,e,t),t);function Ce(s,e){return(t,r,i)=>{let n=o=>o.renderRoot?.querySelector(s)??null;if(e){let{get:o,set:c}=typeof r=="object"?t:i??(()=>{let l=Symbol();return{get(){return this[l]},set(h){this[l]=h}}})();return Z(t,r,{get(){let l=o.call(this);return l===void 0&&(l=n(this),(l!==null||this.hasUpdated)&&c.call(this,l)),l}})}return Z(t,r,{get(){return n(this)}})}}var x=b`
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
`,B=b`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var tt=class extends v{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};tt.styles=[x,B,b`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],d([m()],tt.prototype,"text",2),d([m({type:Boolean,reflect:!0,attribute:"on-sidebar"})],tt.prototype,"onSidebar",2),tt=d([y("erpl-section-label")],tt);var q=class extends Event{constructor(e,t,r,i){super("context-request",{bubbles:!0,composed:!0}),this.context=e,this.contextTarget=t,this.callback=r,this.subscribe=i??!1}};var nt=class{constructor(e,t,r,i){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(n,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=n,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(n,o)),this.unsubscribe=o},this.host=e,t.context!==void 0){let n=t;this.context=n.context,this.callback=n.callback,this.subscribe=n.subscribe??!1}else this.context=t,this.callback=r,this.subscribe=i??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new q(this.context,this.host,this.t,this.subscribe))}};var Rt=class{get value(){return this.o}set value(e){this.setValue(e)}setValue(e,t=!1){let r=t||!Object.is(e,this.o);this.o=e,r&&this.updateObservers()}constructor(e){this.subscriptions=new Map,this.updateObservers=()=>{for(let[t,{disposer:r}]of this.subscriptions)t(this.o,r)},e!==void 0&&(this.value=e)}addCallback(e,t,r){if(!r)return void e(this.value);this.subscriptions.has(e)||this.subscriptions.set(e,{disposer:()=>{this.subscriptions.delete(e)},consumerHost:t});let{disposer:i}=this.subscriptions.get(e);e(this.value,i)}clearCallbacks(){this.subscriptions.clear()}};var Jt=class extends Event{constructor(e,t){super("context-provider",{bubbles:!0,composed:!0}),this.context=e,this.contextTarget=t}},ot=class extends Rt{constructor(e,t,r){super(t.context!==void 0?t.initialValue:r),this.onContextRequest=i=>{if(i.context!==this.context)return;let n=i.contextTarget??i.composedPath()[0];n!==this.host&&(i.stopPropagation(),this.addCallback(i.callback,n,i.subscribe))},this.onProviderRequest=i=>{if(i.context!==this.context||(i.contextTarget??i.composedPath()[0])===this.host)return;let n=new Set;for(let[o,{consumerHost:c}]of this.subscriptions)n.has(o)||(n.add(o),c.dispatchEvent(new q(this.context,c,o,!0)));i.stopPropagation()},this.host=e,t.context!==void 0?this.context=t.context:this.context=t,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new Jt(this.context,this.host))}};function Yt({context:s}){return(e,t)=>{let r=new WeakMap;if(typeof t=="object")return{get(){return e.get.call(this)},set(i){return r.get(this).setValue(i),e.set.call(this,i)},init(i){return r.set(this,new ot(this,{context:s,initialValue:i})),i}};{e.constructor.addInitializer((o=>{r.set(o,new ot(o,{context:s}))}));let i=Object.getOwnPropertyDescriptor(e,t),n;if(i===void 0){let o=new WeakMap;n={get(){return o.get(this)},set(c){r.get(this).setValue(c),o.set(this,c)},configurable:!0,enumerable:!0}}else{let o=i.set;n={...i,set(c){r.get(this).setValue(c),o?.call(this,c)}}}return void Object.defineProperty(e,t,n)}}}function _({context:s,subscribe:e}){return(t,r)=>{typeof r=="object"?r.addInitializer((function(){new nt(this,{context:s,callback:i=>{t.set.call(this,i)},subscribe:e})})):t.constructor.addInitializer((i=>{new nt(i,{context:s,callback:n=>{i[r]=n},subscribe:e})}))}}var br=["used-by","depends-on","downstream","drivers"],Gt={name:"discover"};function yr(s){let[e="",t=""]=s.split("?",2),r=new URLSearchParams(t),i;try{i=e.split("/").filter(Boolean).map(decodeURIComponent)}catch{return Gt}let[n,o,c]=i;if(i.length===0){let l=r.get("domain");return l?{name:"discover",domain:l}:Gt}if(n==="admin"&&i.length===2&&(o==="sync"||o==="feed"))return{name:o};if(n==="curate"&&o&&i.length===2)return{name:"curate",id:o};if(n==="entity"&&o&&i.length===2)return{name:"entity",id:o};if(n==="entity"&&o&&i.length===3&&c==="relate"){let l=br.find(h=>h===r.get("lens"));return l?{name:"relate",id:o,lens:l}:{name:"relate",id:o}}return Gt}function O(s){switch(s.name){case"discover":return s.domain?`/?${new URLSearchParams({domain:s.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(s.id)}`;case"relate":return`/entity/${encodeURIComponent(s.id)}/relate${s.lens?`?lens=${s.lens}`:""}`;case"curate":return`/curate/${encodeURIComponent(s.id)}`;case"sync":return"/admin/sync";case"feed":return"/admin/feed"}}var Pt=class{constructor(e=window){this.win=e;this.listeners=new Set;this.onPopState=()=>this.show(this.address());this.current=this.address(),e.addEventListener("popstate",this.onPopState)}get route(){return this.current}navigate(e,{replace:t=!1}={}){this.win.history[t?"replaceState":"pushState"](null,"",O(e)),this.show(e)}subscribe(e){return this.listeners.add(e),()=>this.listeners.delete(e)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return yr(this.win.location.pathname+this.win.location.search)}show(e){this.current=e;for(let t of this.listeners)t(e)}};var Qt="erpl-navigate";function et(s,e){s.dispatchEvent(new CustomEvent(Qt,{detail:{route:e},bubbles:!0,composed:!0}))}function D(s,e,t){e.button!==0||e.metaKey||e.ctrlKey||e.shiftKey||e.altKey||(e.preventDefault(),et(s,t))}var k=Symbol.for("erpl-adt-transport");var xr=["ABAP","DDIC","CDS","BW"],$r=s=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${Kt`<path d=${s} />`}</svg>`,Xt={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},M=class extends v{constructor(){super(...arguments);this.route={name:"discover"};this.failure=""}updated(t){t.has("transport")&&this.load()}async load(){let t=this.transport;if(this.stats=void 0,this.types=void 0,this.failure="",!!t)try{let[r,i]=await Promise.all([t.stats(),t.objectTypes()]);if(t!==this.transport)return;this.stats=r,this.types=i}catch(r){if(t!==this.transport)return;this.failure=r instanceof Error?r.message:String(r)}}render(){let{route:t,stats:r}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${Kt`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:Xt.discover,current:t.name==="entity"||t.name==="discover"&&!t.domain,count:r?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:Xt.sync,current:t.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:Xt.feed,current:t.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${xr.map(i=>{let n=this.count(i);return this.link({name:"discover",domain:i},i,{current:t.name==="discover"&&t.domain===i,count:n,empty:n===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(t){return this.types?.filter(r=>r.domain===t).reduce((r,i)=>r+i.count,0)}link(t,r,i){return a`<a
      href=${O(t)}
      class=${i.empty?"empty":""}
      aria-current=${i.current?"page":p}
      @click=${n=>D(this,n,t)}
    >
      ${i.icon?$r(i.icon):p}
      <span class="label">${r}</span>
      ${i.count===void 0?p:a`<span class="count">${i.count}</span>`}
      ${i.extra??p}
    </a>`}alert(){let t=this.stats?.cacheLastRun?.status;if(!t||t==="ok")return p;let r=`Last sync ${t}`;return a`<span class="alert" role="img" aria-label=${r} title=${r}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return p;let{schemaVersion:t,cacheSyncedAt:r}=this.stats,i=[t?`schema v${t}`:"",r?`synced ${r.slice(11,16)}`:""].filter(Boolean);return i.length===0?p:a`<footer title=${r??p}>${i.join(" · ")}</footer>`}};M.styles=[x,b`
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
    `],d([_({context:k,subscribe:!0}),m({attribute:!1})],M.prototype,"transport",2),d([m({attribute:!1})],M.prototype,"route",2),d([f()],M.prototype,"stats",2),d([f()],M.prototype,"types",2),d([f()],M.prototype,"failure",2),M=d([y("erpl-sidebar")],M);var U={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},at=s=>(...e)=>({_$litDirective$:s,values:e}),H=class{constructor(e){}get _$AU(){return this._$AM._$AU}_$AT(e,t,r){this._$Ct=e,this._$AM=t,this._$Ci=r}_$AS(e,t){return this.update(e,t)}update(e,t){return this.render(...t)}};var{I:wr}=we,_e=s=>s;var Se=s=>s.strings===void 0,Ae=()=>document.createComment(""),lt=(s,e,t)=>{let r=s._$AA.parentNode,i=e===void 0?s._$AB:e._$AA;if(t===void 0){let n=r.insertBefore(Ae(),i),o=r.insertBefore(Ae(),i);t=new wr(n,o,s,s.options)}else{let n=t._$AB.nextSibling,o=t._$AM,c=o!==s;if(c){let l;t._$AQ?.(s),t._$AM=s,t._$AP!==void 0&&(l=s._$AU)!==o._$AU&&t._$AP(l)}if(n!==i||c){let l=t._$AA;for(;l!==n;){let h=_e(l).nextSibling;_e(r).insertBefore(l,i),l=h}}}return t},z=(s,e,t=s)=>(s._$AI(e,t),s),kr={},ct=(s,e=kr)=>s._$AH=e,Te=s=>s._$AH,Ot=s=>{s._$AR(),s._$AA.remove()};var Zt=at(class extends H{constructor(s){if(super(s),s.type!==U.PROPERTY&&s.type!==U.ATTRIBUTE&&s.type!==U.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!Se(s))throw Error("`live` bindings can only contain a single expression")}render(s){return s}update(s,[e]){if(e===S||e===p)return e;let t=s.element,r=s.name;if(s.type===U.PROPERTY){if(e===t[r])return S}else if(s.type===U.BOOLEAN_ATTRIBUTE){if(!!e===t.hasAttribute(r))return S}else if(s.type===U.ATTRIBUTE&&t.getAttribute(r)===e+"")return S;return ct(s),e}});var V=class extends v{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:p}
      </div>
      <slot name="actions"></slot>
    </div>`}};V.styles=[x,b`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],d([m()],V.prototype,"title",2),d([m()],V.prototype,"subtitle",2),d([m({type:Boolean,reflect:!0})],V.prototype,"entity",2),V=d([y("erpl-page-header")],V);var pt=class extends v{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};pt.styles=[x,b`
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
    `],d([m({reflect:!0})],pt.prototype,"kind",2),pt=d([y("erpl-pill")],pt);var te=["Public","Internal","Confidential"],Cr=["definition","owner","lob","confidentiality"],_r=s=>te.find(e=>e.toLowerCase()===s.toLowerCase())??s,Ar=s=>({definition:s.bizDefinition??"",owner:s.bizOwner??"",lob:s.bizLob??"",confidentiality:_r(s.bizConfidentiality??"")}),Re=s=>s instanceof Error?s.message:String(s),T=class extends v{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error=""}willUpdate(t){(t.has("transport")||t.has("entityId"))&&this.load()}updated(){let t=this.renderRoot.querySelector("select");t&&(t.value=this.draft.confidentiality)}async load(){let{transport:t,entityId:r}=this;if(this.entity=void 0,this.saving=!1,this.error="",!t||!r)return;let i=()=>t===this.transport&&r===this.entityId;try{let n=await t.getEntity(r);if(!i())return;n&&(this.initial=this.draft=Ar(n)),this.entity=n}catch(n){i()&&(this.error=Re(n))}}changes(){let t={};for(let r of Cr){let i=this.draft[r].trim();i!==this.initial[r].trim()&&(t[r]=i)}return t}back(){et(this,{name:"entity",id:this.entityId})}async save(t){t.preventDefault();let{transport:r,entityId:i}=this,n=this.changes();if(!(!r||this.saving||Object.keys(n).length===0)){this.saving=!0,this.error="";try{await r.annotate(i,n),i===this.entityId&&this.back()}catch(o){i===this.entityId&&(this.error=`Save failed: ${Re(o)}`)}finally{i===this.entityId&&(this.saving=!1)}}}edit(t){return r=>{this.draft={...this.draft,[t]:r.target.value}}}line(t,r){return a`<div>
      <label for=${t}>${r}</label>
      <input id=${t} name=${t} autocomplete="off" .value=${Zt(this.draft[t])} @input=${this.edit(t)} />
    </div>`}renderSelect(){let t=this.initial.confidentiality,r=["",...te,...t&&!te.includes(t)?[t]:[]];return a`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit("confidentiality")}>
        ${r.map(i=>a`<option value=${i}>${i||"(unset)"}</option>`)}
      </select>
    </div>`}renderForm(){let t=Object.keys(this.changes()).length>0;return a`<form @submit=${this.save}>
      <div class="panel">
        <div>
          <label for="definition">Definition</label>
          <textarea
            id="definition"
            name="definition"
            rows="4"
            .value=${Zt(this.draft.definition)}
            @input=${this.edit("definition")}
          ></textarea>
        </div>
        ${this.line("owner","Owner")} ${this.line("lob","Line of business")} ${this.renderSelect()}
      </div>
      <div class="actions">
        ${t?a`<erpl-pill kind="warning">Unsaved changes</erpl-pill>`:p}
        <span class="spacer"></span>
        <button type="button" ?disabled=${this.saving} @click=${this.back}>Cancel</button>
        <button type="submit" class="primary" ?disabled=${!t||this.saving}>Save</button>
      </div>
    </form>`}render(){let{entity:t}=this,r=t?[t.domain,t.objectType,t.technicalName].join(" · "):"";return a`
      ${t?a`<erpl-page-header entity title=${t.displayName||t.technicalName} subtitle=${r}>
            </erpl-page-header>
            ${this.renderForm()}`:p}
      ${t===null?a`<p class="muted">Entity not found</p>`:p}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:p}
      ${this.transport&&this.entityId&&t===void 0&&!this.error?a`<p class="meta">Loading…</p>`:p}
    `}};T.styles=[x,b`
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
    `],d([m({attribute:"entity-id"})],T.prototype,"entityId",2),d([_({context:k,subscribe:!0}),m({attribute:!1})],T.prototype,"transport",2),d([f()],T.prototype,"entity",2),d([f()],T.prototype,"initial",2),d([f()],T.prototype,"draft",2),d([f()],T.prototype,"saving",2),d([f()],T.prototype,"error",2),T=d([y("erpl-curate")],T);var Pe=at(class extends H{constructor(){super(...arguments),this.key=p}render(s,e){return this.key=s,e}update(s,[e,t]){return e!==this.key&&(ct(s),this.key=e),t}});var Oe=(s,e,t)=>{let r=new Map;for(let i=e;i<=t;i++)r.set(s[i],i);return r},Me=at(class extends H{constructor(s){if(super(s),s.type!==U.CHILD)throw Error("repeat() can only be used in text expressions")}dt(s,e,t){let r;t===void 0?t=e:e!==void 0&&(r=e);let i=[],n=[],o=0;for(let c of s)i[o]=r?r(c,o):o,n[o]=t(c,o),o++;return{values:n,keys:i}}render(s,e,t){return this.dt(s,e,t).values}update(s,[e,t,r]){let i=Te(s),{values:n,keys:o}=this.dt(e,t,r);if(!Array.isArray(i))return this.ut=o,n;let c=this.ut??=[],l=[],h,w,u=0,g=i.length-1,$=0,C=n.length-1;for(;u<=g&&$<=C;)if(i[u]===null)u++;else if(i[g]===null)g--;else if(c[u]===o[$])l[$]=z(i[u],n[$]),u++,$++;else if(c[g]===o[C])l[C]=z(i[g],n[C]),g--,C--;else if(c[u]===o[C])l[C]=z(i[u],n[C]),lt(s,l[C+1],i[u]),u++,C--;else if(c[g]===o[$])l[$]=z(i[g],n[$]),lt(s,i[u],i[g]),g--,$++;else if(h===void 0&&(h=Oe(o,$,C),w=Oe(c,u,g)),h.has(c[u]))if(h.has(c[g])){let j=w.get(o[$]),It=j!==void 0?i[j]:null;if(It===null){let ne=lt(s,i[u]);z(ne,n[$]),l[$]=ne}else l[$]=z(It,n[$]),lt(s,i[u],It),i[j]=null;$++}else Ot(i[g]),g--;else Ot(i[u]),u++;for(;$<=C;){let j=lt(s,l[C+1]);z(j,n[$]),l[$++]=j}for(;u<=g;){let j=i[u++];j!==null&&Ot(j)}return this.ut=o,ct(s,l),S}});var E=class extends v{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(t){let r=new Set(this.open);r.delete(t)||r.add(t),this.open=r}cells(t,r=""){return t.map((i,n)=>a`<div class="cell ${r}" style="flex-grow:${this.columns?.[n]??1}">${i}</div>`)}renderRow(t,r,i){let n=t.detail!==void 0&&t.detail!==null,o=n&&this.open.has(r),c=n?()=>this.toggle(r):t.onClick,l=h=>{h.target!==h.currentTarget||h.key!=="Enter"&&h.key!==" "||(h.preventDefault(),c?.())};return a`<div class="item">
      <div
        class="line row"
        role=${c?"button":p}
        tabindex=${c?"0":p}
        aria-expanded=${n?String(o):p}
        @click=${c??p}
        @keydown=${c?l:p}
      >
        ${i?a`<span class="chevron" aria-hidden="true">${n?o?"▾":"▸":""}</span>`:p}
        ${this.cells(t.cells)}
      </div>
      ${o?a`<div class="detail">${t.detail}</div>`:p}
    </div>`}render(){let t=this.rows.some(r=>r.detail!==void 0&&r.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${t?a`<span class="chevron"></span>`:p}
            ${this.cells(this.header.map(r=>r.toUpperCase()),"caps")}
          </div>`:p}
      ${Me(this.rows,(r,i)=>r.id??`#${i}`,(r,i)=>this.renderRow(r,r.id??`#${i}`,t))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:p}
    `}};E.styles=[x,B,b`
      .line { display: flex; align-items: center; gap: var(--space-sm); min-height: 30px; padding: 5px 0; }
      .cell { flex-basis: 0; min-width: 0; overflow-wrap: anywhere; }
      .chevron { width: 12px; flex: none; color: var(--ink-subtle); }
      .head { border-bottom: 1px solid var(--line); }
      .item + .item { border-top: 1px solid var(--line); }
      .row[tabindex] { cursor: pointer; }
      .row[tabindex]:hover { background: var(--inset-bg); }
      .detail { background: var(--inset-bg); padding: var(--space-xs) var(--space-sm) var(--space-xs) 24px; }
      .empty { padding: var(--space-xs) 0; color: var(--ink-subtle); }
    `],d([m({attribute:!1})],E.prototype,"header",2),d([m({attribute:!1})],E.prototype,"rows",2),d([m({attribute:!1})],E.prototype,"columns",2),d([m({attribute:"empty-text"})],E.prototype,"emptyText",2),d([f()],E.prototype,"open",2),E=d([y("erpl-divided-table")],E);var dt=class extends v{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(t=>a`<dt class="muted">${t.label}</dt><dd class=${t.mono?"mono":""}>${t.value??""}</dd>`)}
    </dl>`}};dt.styles=[x,b`
      dl { display: grid; grid-template-columns: var(--kv-key-width, 160px) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
    `],d([m({attribute:!1})],dt.prototype,"entries",2),dt=d([y("erpl-kv-table")],dt);function Mt(s,e){return s===null?null:s?e?`Yes (${e})`:"Yes":"No"}function ee(s){return s.constant!==null?`constant '${s.constant}'`:s.source??(s.isNull?"null":"")}function Ee(s){let e=Array.from({length:Math.max(s.leftFields.length,s.rightFields.length)},(r,i)=>`${s.leftFields[i]??"?"} = ${s.rightFields[i]??"?"}`).join(", "),t=Object.entries(s.properties).map(([r,i])=>`${r} ${i}`);return[e,...t].filter(Boolean).join(" · ")}function re(s,e){return s?e?a`${s} (${e})`:s:null}function Ne(s,e){return[s.formula,s.constant!==null?`constant '${s.constant}'`:null,s.lookupObject!==null?a`${["lookup",s.lookupType].filter(Boolean).join(" ")} ${e(s.lookupObject)}`:null,[s.routineClass,s.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((r,i)=>a`${i?" · ":""}${r}`)}function je(s){return[s.kind,[s.className,s.method].filter(Boolean).join("=>"),s.field].filter(Boolean).join(" · ")}var Et=()=>({refs:new Map,inputs:new Map});async function Le(s){let e=await s(),t=[...e.edges];for(;e.nextCursor!==null;)e=await s(e.nextCursor),t.push(...e.edges);return t}async function Ie(s,e){let t=Et(),{id:r,bw:i}=e;if(!i||!(i.infoObject||i.hcpr||i.trfn))return t;let n=async()=>{let c=await Le(l=>s.edgesFrom(r,{maxResults:500,cursor:l}));for(let l of c)l.resolution==="resolved"&&l.toTechnicalName&&t.refs.set(l.toTechnicalName,l.toId)},o=async()=>{let c=await Le(l=>s.whereUsed(r,{maxResults:500,cursor:l}));for(let l of c)l.kind==="hcpr_input"&&l.fromTechnicalName&&t.inputs.set(l.fromTechnicalName,l.fromId)};return await Promise.allSettled([n(),i.hcpr?o():Promise.resolve()]),t}var Sr=200,Tr={NAV:"navigation",DIS:"display"},se=s=>s.filter(e=>e.value!==null&&e.value!==void 0&&e.value!==""),N=class extends v{constructor(){super(...arguments);this.references=Et();this.filter="";this.showUnread=!1}willUpdate(t){t.has("entity")&&(this.filter="",this.showUnread=!1),(t.has("entity")||t.has("transport"))&&this.resolve()}async resolve(){let{entity:t,transport:r}=this;if(this.references=Et(),!t||!r)return;let i=await Ie(r,t);t===this.entity&&r===this.transport&&(this.references=i)}name(t,r=this.references.refs){if(!t)return t;let i=r.get(t);if(!i)return t;let n={name:"entity",id:i};return a`<a href=${O(n)} @click=${o=>D(this,o,n)}>${t}</a>`}block(t,r,i){return a`<section data-block=${t}>
      <erpl-section-label .text=${r}></erpl-section-label>
      ${i}
    </section>`}unread(t){if(t.schemaComplete)return p;let r=Math.max(t.unknownPartsTotal,t.unknownParts.length),i=r?`${r} ${r===1?"part":"parts"} not read`:"Some parts not read",n=r-t.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${i} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul class="mono">${t.unknownParts.map(o=>a`<li>${o}</li>`)}</ul>
            ${n>0?a`<p class="meta">… and ${n} more</p>`:p}`:p}
    </div>`}infoObject(t){let r=t.stockCoverage,i=[t.textsLanguageDependent?"language-dependent":"",t.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),n=(h,w)=>({label:h,value:w&&this.name(w),mono:!0}),o=t.exceptionAggregation?{label:"Exception aggregation",value:t.exceptionRefIobj?a`${t.exceptionAggregation} by ${this.name(t.exceptionRefIobj)}`:t.exceptionAggregation}:n("Reference characteristic",t.exceptionRefIobj),c=se([{label:"Type",value:t.iobjType},{label:"Aggregation",value:t.aggregation},o,n("Unit",t.unitIobj),{label:"Fixed unit",value:t.fixedUnit},{label:"Fixed currency",value:t.fixedCurrency},{label:"Decimals",value:t.decimals},{label:"Non-cumulative",value:t.isNonCumulative?"Yes":null},n("Inflow",t.inflowIobj),n("Outflow",t.outflowIobj),n("Value change",t.valueChangeIobj),{label:"Stock coverage periods",value:r?.periods},{label:"Stock coverage calculation",value:r?.calculationType},n("Stock key figure",r?.stockKeyfigure??null),n("Demand key figure",r?.demandKeyfigure??null),{label:"Time granularity",value:r?.timeGranularity},{label:"Compounded with",value:t.compounding.length?t.compounding.map((h,w)=>a`${w?", ":""}${this.name(h)}`):null,mono:!0},{label:"Master data",value:Mt(t.hasMasterData)},{label:"Texts",value:Mt(t.hasTexts,i)},{label:"Hierarchies",value:Mt(t.hasHierarchies,t.hierarchyTimeDependency)}]),l=t.attributes.map(h=>({id:h.name,cells:[a`<span class="mono">${this.name(h.name)}</span>`,[h.type&&(Tr[h.type]??h.type),h.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${h.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${c}></erpl-kv-table>`)}
      ${l.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${l}
          ></erpl-divided-table>`):p}
    `}nodes(t){let r=[...t.nodes];for(let{node:i}of t.inputs)r.some(n=>n.name===i)||r.push({name:i,type:null,isDefault:!1,joins:[]});return r.map(i=>{let n=t.inputs.filter(o=>o.node===i.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(t.mappings.filter(c=>c.node===i.name&&c.input===o.input).length)]}));return this.block(`node-${i.name}`,`${i.type??"node"} ${i.name}`,a`
        ${i.joins.map(o=>a`<p class="join mono">Join: ${Ee(o)}</p>`)}
        ${n.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${n}
            ></erpl-divided-table>`:p}
      `)})}mappings(t){if(!t.mappings.length)return p;let r=this.filter.trim().toLowerCase(),i=r?t.mappings.filter(l=>[l.target,ee(l),l.input,l.node].some(h=>h.toLowerCase().includes(r))):t.mappings,n=new Set(t.mappings.map(l=>l.node)).size>1,o=i.slice(0,Sr).map(l=>({id:`${l.node}/${l.input}/${l.target}`,cells:[a`<span class="mono">${this.name(l.target)}</span>`,a`<span class="mono">← ${ee(l)}</span>`,a`<span class="mono muted">${l.input}</span>`,...n?[a`<span class="mono muted">${l.node}</span>`]:[]]})),c=i.length-o.length;return this.block("mappings","Mappings",a`
      <input
        type="search"
        aria-label="Filter mappings"
        placeholder="Filter ${t.mappings.length} mappings by field or input"
        .value=${this.filter}
        @input=${l=>this.filter=l.target.value}
      />
      <erpl-divided-table
        .header=${["Target","Source","Input",...n?["Node"]:[]]}
        .rows=${o}
        empty-text="No mapping matches"
      ></erpl-divided-table>
      ${c>0?a`<p class="meta">${c} more — narrow the filter.</p>`:p}
    `)}transformation(t){let r=se([{label:"Source",value:re(this.name(t.sourceName),t.sourceType),mono:!0},{label:"Target",value:re(this.name(t.targetName),t.targetType),mono:!0}]),i=t.rules.map((o,c)=>({id:`rule-${c}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${Ne(o,l=>this.name(l))}</span>`]})),n=t.routines.map((o,c)=>({id:`routine-${c}`,cells:[a`<span class="mono">${je(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${r}></erpl-kv-table>`)}
      ${i.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${i}
          ></erpl-divided-table>`):p}
      ${n.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${n}></erpl-divided-table>`):p}
    `}other(t){if(t.infoObject||t.adso||t.hcpr||t.trfn)return p;let r=Object.keys(t.raw).filter(i=>i!=="schema_complete"&&!i.startsWith("unknown_parts"));return r.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${r.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):p}render(){let t=this.entity?.bw;if(!t)return p;let r=t.adso?se([{label:"Model type",value:t.adso.modelType},...t.adso.rows]):[];return a`
      ${this.unread(t)}
      ${t.infoObject?this.infoObject(t.infoObject):p}
      ${t.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${r}></erpl-kv-table>`):p}
      ${t.hcpr?[this.nodes(t.hcpr),this.mappings(t.hcpr)]:p}
      ${t.trfn?this.transformation(t.trfn):p}
      ${this.other(t)}
    `}};N.styles=[x,b`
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
    `],d([m({attribute:!1})],N.prototype,"entity",2),d([_({context:k,subscribe:!0}),m({attribute:!1})],N.prototype,"transport",2),d([f()],N.prototype,"references",2),d([f()],N.prototype,"filter",2),d([f()],N.prototype,"showUnread",2),N=d([y("erpl-bw-section")],N);var ie=s=>typeof s=="object"&&s!==null&&!Array.isArray(s);var De=s=>Array.isArray(s)?s.filter(ie):[],Nt=s=>typeof s=="string"?s:null;function jt(s,e){let t=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate()),r=Math.round((t(e)-t(s))/864e5);return r===0?"today":r===1?"yesterday":r>1&&r<=7?`${r} days ago`:new Date(t(s)).toISOString().slice(0,10)}function Ue(s){return["changed","added","removed","unchanged"].filter(t=>(s[t]??0)>0).map(t=>`${s[t]} ${t}`).join(" · ")||"No changes"}var Rr=7;function qe(s){if(!s)return null;let e=new Date(s.replace(" ","T"));return Number.isNaN(e.getTime())?null:e}function He(s,e){let t=qe(s.extractedAt);return[s.domain,s.objectType,s.technicalName,t&&`extracted ${jt(t,e)}`].filter(Boolean).join(" · ")}function ze(s,e){if(s.bw&&(!s.bw.schemaComplete||s.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(s.isCurated)return{kind:"success",label:"Curated"};let t=qe(s.extractedAt),r=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate());return t&&(r(e)-r(t))/864e5>Rr?{kind:"neutral",label:"Stale"}:null}var Pr=["Public","Internal","Confidential"];function Or(s){return Pr.find(t=>t.toLowerCase()===s?.toLowerCase())??s}var Ve=s=>s.filter(e=>!!e.value);function Fe(s){return Ve([{label:"Definition",value:s.bizDefinition},{label:"Owner",value:s.bizOwner},{label:"Line of business",value:s.bizLob},{label:"Confidentiality",value:Or(s.bizConfidentiality)},{label:"Curated by",value:s.bizCuratedBy},{label:"Curated at",value:s.bizCuratedAt?.slice(0,16)}])}function Ke(s){if(!s.dataType)return"";let e=s.notes?.precision,t=s.length??(typeof e=="number"?e:null);return t===null?s.dataType:`${s.dataType}(${s.decimals?`${t},${s.decimals}`:t})`}function Mr(s){return ie(s)?[[s.low,s.high].filter(t=>t!==void 0&&t!=="").join(" – "),s.text].filter(Boolean).join(" "):String(s)}var Er=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function Nr(s){return s.annotations?s.annotations.map(String):Object.entries(s.notes??{}).filter(([e,t])=>!Er.has(e)&&!(e==="info_object"&&t===s.name)).map(([e,t])=>`${e}: ${typeof t=="object"?JSON.stringify(t):t}`)}var Be=s=>s.length?a`${s.map(e=>a`<div>${e}</div>`)}`:null;function We(s){return Ve([{label:"Check table",value:s.checkTable,mono:!0},{label:"Fixed values",value:Be((s.fixedValues??[]).map(Mr))},{label:"Aggregation",value:s.aggregation},{label:"Unit",value:s.unit,mono:!0},{label:"Exception aggregation",value:s.exceptionAggregation},{label:"Non-cumulative",value:s.nonCumulative?"Yes":null},{label:"Formula",value:s.formula,mono:!0},{label:"Source expression",value:s.sourceExpression,mono:!0},{label:"Annotations",value:Be(Nr(s)),mono:!0}])}var P=class extends v{constructor(){super(...arguments);this.entityId="";this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=t=>{let r=this.renderRoot.querySelector(".more");r&&!t.composedPath().includes(r)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(t){(t.has("entityId")||t.has("transport"))&&this.load()}async load(){let t=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let r=await this.transport.getEntity(this.entityId);t===this.request&&(this.entity=r)}catch(r){t===this.request&&(this.failure=r instanceof Error?r.message:String(r))}}closeMenu(t){t.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(t,r){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,et(this,r)}}>${t}</button>`}link(t,r,i=""){return a`<a class=${i} href=${O(t)}
      @click=${n=>D(this,n,t)}>${r}</a>`}renderHeader(t,r){let i=ze(t,r);return a`<header>
      <erpl-page-header entity title=${t.displayName||t.technicalName}>
        ${i?a`<erpl-pill slot="pill" kind=${i.kind}>${i.label}</erpl-pill>`:p}
        <div slot="actions" class="actions">
          ${this.link({name:"curate",id:t.id},"Curate","primary")}
          <div class="more" @keydown=${this.closeMenu}>
            <button aria-label="More actions" aria-haspopup="menu" aria-expanded=${String(this.menuOpen)}
              @click=${()=>this.menuOpen=!this.menuOpen}>…</button>
            ${this.menuOpen?a`<div role="menu">
                  ${this.menuItem("Export",{name:"feed"})}
                  ${this.menuItem("Relationships",{name:"relate",id:t.id})}
                </div>`:p}
          </div>
        </div>
      </erpl-page-header>
      <div class="subtitle mono">${He(t,r)}</div>
    </header>`}renderContext(t){let r=Fe(t);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${r.length?a`<erpl-kv-table .entries=${r}></erpl-kv-table>`:a`<p class="muted">Not curated yet ·
            ${this.link({name:"curate",id:t.id},"Add business context")}</p>`}
    </section>`}renderFields(t){if(!t.fields.length)return p;let r=t.fields.map(i=>{let n=We(i);return{id:i.name,cells:[a`<span class="mono">${i.name}</span>${i.isKey?a` <span class="meta">key</span>`:p}`,i.role?.replace(/_/g," ")??"",a`<span class="mono">${Ke(i)}</span>`,i.description??""],detail:n.length?a`<erpl-kv-table .entries=${n}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${Pe(t.id,a`<erpl-divided-table .header=${["Name","Role","Type","Description"]}
          .columns=${[3,2,2,4]} .rows=${r}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let t=this.entity;if(t===void 0)return a`<p class="note">Loading…</p>`;if(t===null)return a`<p class="note">This entity is not in the catalog.</p>`;let r=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(t,r)} ${this.renderContext(t)}
      ${t.bw?a`<erpl-bw-section .entity=${t} .transport=${this.transport}></erpl-bw-section>`:p}
      ${this.renderFields(t)}
    </div>`}};P.styles=[x,b`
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
    `],d([m({attribute:"entity-id"})],P.prototype,"entityId",2),d([_({context:k,subscribe:!0}),m({attribute:!1})],P.prototype,"transport",2),d([m({attribute:!1})],P.prototype,"now",2),d([f()],P.prototype,"entity",2),d([f()],P.prototype,"failure",2),d([f()],P.prototype,"menuOpen",2),P=d([y("erpl-entity-page")],P);var rt=class extends v{constructor(){super(...arguments);this.entityId=""}render(){return a`<p class="meta">Entity rail: not built yet</p>`}};rt.styles=[x],d([m({attribute:"entity-id"})],rt.prototype,"entityId",2),d([_({context:k,subscribe:!0}),m({attribute:!1})],rt.prototype,"transport",2),rt=d([y("erpl-entity-rail")],rt);var jr=100,Lr=50,Ir=150,A=class extends v{constructor(){super(...arguments);this.selectedId="";this.domain="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.error="";this.searches=0}willUpdate(t){t.has("transport")&&(this.types=void 0,this.listings=new Map,this.loadTree()),(t.has("transport")||t.has("domain"))&&this.text&&this.runSearch()}disconnectedCallback(){super.disconnectedCallback(),clearTimeout(this.timer),this.timer=void 0}async attempt(t){this.error="";try{await t()}catch(r){this.error=r instanceof Error?r.message:String(r)}}loadTree(){let t=this.transport;if(t)return this.attempt(async()=>{let[r,i]=await Promise.all([t.objectTypes(),t.objectSubtypes()]);t===this.transport&&(this.types=r,this.subtypes=i)})}loadRows(t,r){let i=this.transport;if(i)return this.attempt(async()=>{let n=this.listings.get(t),o=await i.search("",{...r,maxResults:jr,cursor:n?.nextCursor??void 0});i!==this.transport||this.listings.get(t)!==n||(this.listings=new Map(this.listings).set(t,{entities:[...n?.entities??[],...o.hits.map(c=>c.entity)],nextCursor:o.hasMore?o.nextCursor:null}))})}async runSearch(t=!1){clearTimeout(this.timer),this.timer=void 0;let r=++this.searches,i=this.transport,n=this.text,o=t?this.hits:null;if(!n||!i){this.hits=null,this.error="";return}await this.attempt(async()=>{let c=await i.search(n,{domain:this.domain||void 0,maxResults:Lr,cursor:o?.nextCursor??void 0});r===this.searches&&(this.hits={entities:[...o?.entities??[],...c.hits.map(l=>l.entity)],nextCursor:c.hasMore?c.nextCursor:null})})}onInput(){this.text=this.input.value.trim(),clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),Ir)}toggle(t,r){let i=new Set(this.toggled);i.delete(t)||i.add(t),this.toggled=i,r&&i.has(t)&&!this.listings.has(t)&&r()}onKeyDown(t){let r=[...this.renderRoot.querySelectorAll("[data-item]")],i=t.composedPath()[0],n=r.indexOf(i),{key:o}=t;if(o==="ArrowDown")r[Math.min(n+1,r.length-1)]?.focus();else if(o==="ArrowUp"&&n>=0)(r[n-1]??this.input).focus();else if(o==="Enter"&&i===this.input)this.timer!==void 0?this.runSearch():this.hits?.entities[0]&&et(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&i.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&i.getAttribute("aria-expanded")==="true")i.click();else return;t.preventDefault()}renderRow(t,r){let i={name:"entity",id:t.id},n=t.displayName&&t.displayName!==t.technicalName;return a`<a
      class="item row level-${r}"
      data-item
      href=${O(i)}
      aria-current=${t.id===this.selectedId?"page":p}
      @click=${o=>D(this,o,i)}
    >
      <span class="mono">${t.technicalName}</span>
      ${n?a`<span class="meta" title=${t.displayName}>${t.displayName}</span>`:p}
    </a>`}renderMore(t,r){return a`<button class="item more level-${t}" data-item @click=${r}>Show more</button>`}renderNode(t,r,i,n,o,c){return a`<button
      class="item node level-${n}"
      data-item
      aria-expanded=${String(o)}
      @click=${()=>this.toggle(t,c)}
    >
      <span class="name">${r}</span><span class="meta">${i}</span>
    </button>`}renderListing(t,r,i,n){let o=this.listings.get(t);if(!o)return p;let c=n?o.entities.filter(n):o.entities;return a`${c.map(l=>this.renderRow(l,i))}
    ${o.nextCursor!==null?this.renderMore(i,()=>this.loadRows(t,r)):p}`}renderType({domain:t,objectType:r,count:i}){let n=`${t}/${r}`,o=this.toggled.has(n),c={domain:t,objectType:r},l=this.subtypes.filter(u=>u.domain===t&&u.objectType===r),h=i>l.reduce((u,g)=>u+g.count,0),w=h?()=>this.loadRows(n,c):void 0;return a`${this.renderNode(n,r,i,1,o,w)}
    ${o?a`${l.map(u=>{let g=`${n}/${u.objectSubtype}`,$={...c,objectSubtype:u.objectSubtype},C=this.toggled.has(g);return a`${this.renderNode(g,u.objectSubtype,u.count,2,C,()=>this.loadRows(g,$))}
          ${C?this.renderListing(g,$,3):p}`})}
        ${h?this.renderListing(n,c,2,u=>!u.objectSubtype):p}`:p}`}renderTree(){if(!this.types)return p;let t=this.types.filter(r=>!this.domain||r.domain===this.domain);return t.length?[...new Set(t.map(r=>r.domain))].map(r=>{let i=t.filter(c=>c.domain===r),n=!this.toggled.has(r),o=i.reduce((c,l)=>c+l.count,0);return a`${this.renderNode(r,r,o,0,n)}
      ${n?i.map(c=>this.renderType(c)):p}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderHits(t){return t.entities.length?a`${t.entities.map(r=>this.renderRow(r,0))}
    ${t.nextCursor!==null?this.renderMore(0,()=>this.runSearch(!0)):p}`:a`<p class="note">Nothing matches.</p>`}render(){return a`<div class="top">
        <input
          type="search"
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
            <a href=${O({name:"discover"})} @click=${t=>D(this,t,{name:"discover"})}>All domains</a>
          </div>`:p}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:p}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};A.styles=[x,b`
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
    `],d([m({attribute:"selected-id"})],A.prototype,"selectedId",2),d([m()],A.prototype,"domain",2),d([_({context:k,subscribe:!0}),m({attribute:!1})],A.prototype,"transport",2),d([f()],A.prototype,"types",2),d([f()],A.prototype,"subtypes",2),d([f()],A.prototype,"toggled",2),d([f()],A.prototype,"listings",2),d([f()],A.prototype,"text",2),d([f()],A.prototype,"hits",2),d([f()],A.prototype,"error",2),d([Ce("input")],A.prototype,"input",2),A=d([y("erpl-catalog-explorer")],A);var F=class extends v{constructor(){super(...arguments);this.selectedId="";this.domain=""}render(){return a`<erpl-catalog-explorer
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
      </div>`}};F.styles=[x,b`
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
    `],d([m({attribute:"selected-id"})],F.prototype,"selectedId",2),d([m()],F.prototype,"domain",2),d([_({context:k,subscribe:!0}),m({attribute:!1})],F.prototype,"transport",2),F=d([y("erpl-discover")],F);var Ye=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],Lt=(s,e)=>s<e?-1:s>e?1:0;function Ge(s){let e=new Map;for(let t of s){let r=Nt(t.package_or_infoarea);if(!r)continue;let i=Nt(t.domain)??"",n=i==="BW",o=Nt(t.system_sid)??"",c=`${n?"infoarea":"package"} ${o} ${r}`,l=e.get(c)??{key:c,name:r,infoarea:n,sid:o,domains:[],count:0};l.domains.includes(i)||(l.domains=[...l.domains,i].sort(Lt)),l.count+=1,e.set(c,l)}return[...e.values()].sort((t,r)=>Lt(t.domains[0],r.domains[0])||Lt(t.name,r.name)||Lt(t.sid,r.sid))}function Qe(s){let e=s.next_cursor;return{hits:De(s.hits),next:s.has_more===!0&&typeof e=="number"?e:null}}var Je=s=>/^[\w./<>-]+$/.test(s)?s:`'${s.replaceAll("'","'\\''")}'`;function Xe(s,e,t){let r=s.infoarea?"--infoarea":"--package";return`erpl-adt catalog build --sid ${Je(e||"<SID>")} ${r} ${Je(s.name)} --format ${t}`}var Dr=500,R=class extends v{constructor(){super(...arguments);this.error="";this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(t){t.has("transport")&&this.load()}async load(){let t=this.transport;if(this.scopes=void 0,this.error="",!!t)try{let r=[],i;do{let n=Qe(await t.callTool("catalog_search",{query:"",max_results:Dr,cursor:i}));r.push(...n.hits),i=n.next??void 0}while(i!==void 0&&t===this.transport);t===this.transport&&(this.scopes=Ge(r))}catch(r){t===this.transport&&(this.error=r instanceof Error?r.message:String(r))}}async copy(t){try{await navigator.clipboard.writeText(t),this.copied="yes"}catch{this.copied="failed"}}renderScopes(t,r){let i=new Set(t.map(n=>n.sid)).size>1;return a`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${t.map(n=>a`<label class="scope">
            <input
              type="radio"
              name="scope"
              .value=${n.key}
              .checked=${n.key===r.key}
              @change=${()=>{this.selected=n.key,this.copied="no"}}
            />
            <span class="name mono">${n.name}</span>
            <span class="meta">${n.infoarea?"InfoArea":"Package"}</span>
            <span class="meta">${n.domains.join(", ")}</span>
            <span class="meta">${n.count} ${n.count===1?"object":"objects"}</span>
            ${i?a`<span class="meta mono">${n.sid}</span>`:p}
          </label>`)}
      </div>
    </section>`}renderFormats(){return a`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${Ye.map(t=>a`<label class="tile">
            <input
              type="radio"
              name="format"
              .value=${t.key}
              .checked=${t.key===this.format}
              @change=${()=>{this.format=t.key,this.copied="no"}}
            />
            <div class="top"><span class="title">${t.title}</span><erpl-pill>${t.badge}</erpl-pill></div>
            <p class="muted">${t.text}</p>
          </label>`)}
      </div>
    </section>`}renderCommand(t){let r=t.sid||this.typedSid,i=Xe(t,r,this.format),n=this.format==="openmetadata"&&!t.domains.some(o=>o==="DDIC"||o==="CDS");return a`<section>
      <erpl-section-label text="Command"></erpl-section-label>
      ${t.sid?p:a`<div class="system">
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
              @input=${o=>{let c=o.target;this.typedSid=c.value.trim().toUpperCase(),this.copied="no"}}
            />
          </div>`}
      <div class="command">
        <code class="mono">${i}</code>
        <button type="button" ?disabled=${!r} @click=${()=>this.copy(i)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:p}
      ${n?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:p}
      <p class="note meta">
        Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let t=this.scopes,r=t?.find(i=>i.key===this.selected)??t?.[0];return a`
      <erpl-page-header title="Export" subtitle="Build a fresh feed from SAP with the command line"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:p}
      ${t&&r?[this.renderScopes(t,r),this.renderFormats(),this.renderCommand(r)]:p}
      ${t&&!r?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:p}
      ${this.transport&&!t&&!this.error?a`<p class="meta">Loading…</p>`:p}
    `}};R.styles=[x,B,b`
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
    `],d([_({context:k,subscribe:!0}),m({attribute:!1})],R.prototype,"transport",2),d([f()],R.prototype,"scopes",2),d([f()],R.prototype,"error",2),d([f()],R.prototype,"selected",2),d([f()],R.prototype,"format",2),d([f()],R.prototype,"typedSid",2),d([f()],R.prototype,"copied",2),R=d([y("erpl-feed-export")],R);var K=class extends v{constructor(){super(...arguments);this.entityId="";this.lens="used-by"}render(){return a`<p class="meta">Relationships: not built yet</p>`}};K.styles=[x],d([m({attribute:"entity-id"})],K.prototype,"entityId",2),d([m()],K.prototype,"lens",2),d([_({context:k,subscribe:!0}),m({attribute:!1})],K.prototype,"transport",2),K=d([y("erpl-relationships")],K);var er=s=>s.slice(0,16);function Ur(s){let[e,t,r]=s.slice(0,10).split("-").map(Number);return!e||!t||!r?er(s):`${jt(new Date(e,t-1,r),new Date)} ${s.slice(11,16)}`}function Ze(s,e){if(s==="ok"||s==="")return p;let t=s.charAt(0).toUpperCase()+s.slice(1);return a`<erpl-pill slot=${e??p} kind="warning">${t}</erpl-pill>`}var tr=s=>s.finishedAt||s.startedAt,W=class extends v{constructor(){super(...arguments);this.error=""}willUpdate(t){t.has("transport")&&this.load()}async load(){let t=this.transport;if(this.data=void 0,this.error="",!!t)try{let[r,i]=await Promise.all([t.stats(),t.syncStatus()]);t===this.transport&&(this.data={stats:r,runs:i})}catch(r){t===this.transport&&(this.error=r instanceof Error?r.message:String(r))}}renderStrip(t){let r=[["Entities",t.entityCount],["Fields",t.fieldCount],["Edges",t.edgeCount],["Unresolved",t.unresolvedEdgeCount,t.unresolvedEdgeCount>0],["Curated",t.curatedEntityCount]];return a`<div class="strip">
      ${r.map(([i,n,o])=>a`<div class="stat">
          <div class="caps">${i.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${n}</div>
        </div>`)}
    </div>`}renderRuns(t){let r=t.map(i=>({id:i.id,cells:[a`<span class="mono">${er(tr(i))}</span>`,i.scope,a`<span class="muted">${i.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${Ue(i)}</span>${Ze(i.status)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[2,3,2,4]}
        .rows=${r}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let t=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${t?`Last run ${Ur(tr(t))} · ${t.scope}`:""}>
        ${t?Ze(t.status,"pill"):p}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:p}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:p}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:p}
    `}};W.styles=[x,B,b`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],d([_({context:k,subscribe:!0}),m({attribute:!1})],W.prototype,"transport",2),d([f()],W.prototype,"data",2),d([f()],W.prototype,"error",2),W=d([y("erpl-sync-status")],W);var st=class extends v{constructor(){super();this.route={name:"discover"};this.addEventListener(Qt,t=>{t.stopPropagation(),this.router?.navigate(t.detail.route)})}connectedCallback(){super.connectedCallback(),this.router=new Pt,this.route=this.router.route,this.router.subscribe(t=>this.route=t)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}render(){let t=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <main class=${t?"flush":""}>${this.view(this.route)}</main>`}view(t){switch(t.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${t.name==="entity"?t.id:""}
          domain=${t.name==="discover"&&t.domain||p}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${t.id} lens=${t.lens??"used-by"}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${t.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export></erpl-feed-export>`}}};st.styles=[x,b`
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
    `],d([Yt({context:k}),m({attribute:!1})],st.prototype,"transport",2),d([f()],st.prototype,"route",2),st=d([y("erpl-app-shell")],st);
