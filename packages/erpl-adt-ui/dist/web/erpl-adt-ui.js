var Cn=Object.defineProperty;var Tn=Object.getOwnPropertyDescriptor;var p=(t,r,e,n)=>{for(var i=n>1?void 0:n?Tn(r,e):r,s=t.length-1,o;s>=0;s--)(o=t[s])&&(i=(n?o(r,e,i):o(i))||i);return n&&i&&Cn(r,e,i),i};var Fe=globalThis,qe=Fe.ShadowRoot&&(Fe.ShadyCSS===void 0||Fe.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,pt=Symbol(),Lt=new WeakMap,Ee=class{constructor(r,e,n){if(this._$cssResult$=!0,n!==pt)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=r,this.t=e}get styleSheet(){let r=this.o,e=this.t;if(qe&&r===void 0){let n=e!==void 0&&e.length===1;n&&(r=Lt.get(e)),r===void 0&&((this.o=r=new CSSStyleSheet).replaceSync(this.cssText),n&&Lt.set(e,r))}return r}toString(){return this.cssText}},Ut=t=>new Ee(typeof t=="string"?t:t+"",void 0,pt),_=(t,...r)=>{let e=t.length===1?t[0]:r.reduce((n,i,s)=>n+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(i)+t[s+1],t[0]);return new Ee(e,t,pt)},Ft=(t,r)=>{if(qe)t.adoptedStyleSheets=r.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of r){let n=document.createElement("style"),i=Fe.litNonce;i!==void 0&&n.setAttribute("nonce",i),n.textContent=e.cssText,t.appendChild(n)}},ut=qe?t=>t:t=>t instanceof CSSStyleSheet?(r=>{let e="";for(let n of r.cssRules)e+=n.cssText;return Ut(e)})(t):t;var{is:Sn,defineProperty:Rn,getOwnPropertyDescriptor:An,getOwnPropertyNames:On,getOwnPropertySymbols:En,getPrototypeOf:Nn}=Object,Ve=globalThis,qt=Ve.trustedTypes,Dn=qt?qt.emptyScript:"",Pn=Ve.reactiveElementPolyfillSupport,Ne=(t,r)=>t,De={toAttribute(t,r){switch(r){case Boolean:t=t?Dn:null;break;case Object:case Array:t=t==null?t:JSON.stringify(t)}return t},fromAttribute(t,r){let e=t;switch(r){case Boolean:e=t!==null;break;case Number:e=t===null?null:Number(t);break;case Object:case Array:try{e=JSON.parse(t)}catch{e=null}}return e}},He=(t,r)=>!Sn(t,r),Vt={attribute:!0,type:String,converter:De,reflect:!1,useDefault:!1,hasChanged:He};Symbol.metadata??=Symbol("metadata"),Ve.litPropertyMetadata??=new WeakMap;var Y=class extends HTMLElement{static addInitializer(r){this._$Ei(),(this.l??=[]).push(r)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(r,e=Vt){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(r)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(r,e),!e.noAccessor){let n=Symbol(),i=this.getPropertyDescriptor(r,n,e);i!==void 0&&Rn(this.prototype,r,i)}}static getPropertyDescriptor(r,e,n){let{get:i,set:s}=An(this.prototype,r)??{get(){return this[e]},set(o){this[e]=o}};return{get:i,set(o){let l=i?.call(this);s?.call(this,o),this.requestUpdate(r,l,n)},configurable:!0,enumerable:!0}}static getPropertyOptions(r){return this.elementProperties.get(r)??Vt}static _$Ei(){if(this.hasOwnProperty(Ne("elementProperties")))return;let r=Nn(this);r.finalize(),r.l!==void 0&&(this.l=[...r.l]),this.elementProperties=new Map(r.elementProperties)}static finalize(){if(this.hasOwnProperty(Ne("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(Ne("properties"))){let e=this.properties,n=[...On(e),...En(e)];for(let i of n)this.createProperty(i,e[i])}let r=this[Symbol.metadata];if(r!==null){let e=litPropertyMetadata.get(r);if(e!==void 0)for(let[n,i]of e)this.elementProperties.set(n,i)}this._$Eh=new Map;for(let[e,n]of this.elementProperties){let i=this._$Eu(e,n);i!==void 0&&this._$Eh.set(i,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(r){let e=[];if(Array.isArray(r)){let n=new Set(r.flat(1/0).reverse());for(let i of n)e.unshift(ut(i))}else r!==void 0&&e.push(ut(r));return e}static _$Eu(r,e){let n=e.attribute;return n===!1?void 0:typeof n=="string"?n:typeof r=="string"?r.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(r=>this.enableUpdating=r),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(r=>r(this))}addController(r){(this._$EO??=new Set).add(r),this.renderRoot!==void 0&&this.isConnected&&r.hostConnected?.()}removeController(r){this._$EO?.delete(r)}_$E_(){let r=new Map,e=this.constructor.elementProperties;for(let n of e.keys())this.hasOwnProperty(n)&&(r.set(n,this[n]),delete this[n]);r.size>0&&(this._$Ep=r)}createRenderRoot(){let r=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return Ft(r,this.constructor.elementStyles),r}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(r=>r.hostConnected?.())}enableUpdating(r){}disconnectedCallback(){this._$EO?.forEach(r=>r.hostDisconnected?.())}attributeChangedCallback(r,e,n){this._$AK(r,n)}_$ET(r,e){let n=this.constructor.elementProperties.get(r),i=this.constructor._$Eu(r,n);if(i!==void 0&&n.reflect===!0){let s=(n.converter?.toAttribute!==void 0?n.converter:De).toAttribute(e,n.type);this._$Em=r,s==null?this.removeAttribute(i):this.setAttribute(i,s),this._$Em=null}}_$AK(r,e){let n=this.constructor,i=n._$Eh.get(r);if(i!==void 0&&this._$Em!==i){let s=n.getPropertyOptions(i),o=typeof s.converter=="function"?{fromAttribute:s.converter}:s.converter?.fromAttribute!==void 0?s.converter:De;this._$Em=i;let l=o.fromAttribute(e,s.type);this[i]=l??this._$Ej?.get(i)??l,this._$Em=null}}requestUpdate(r,e,n,i=!1,s){if(r!==void 0){let o=this.constructor;if(i===!1&&(s=this[r]),n??=o.getPropertyOptions(r),!((n.hasChanged??He)(s,e)||n.useDefault&&n.reflect&&s===this._$Ej?.get(r)&&!this.hasAttribute(o._$Eu(r,n))))return;this.C(r,e,n)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(r,e,{useDefault:n,reflect:i,wrapped:s},o){n&&!(this._$Ej??=new Map).has(r)&&(this._$Ej.set(r,o??e??this[r]),s!==!0||o!==void 0)||(this._$AL.has(r)||(this.hasUpdated||n||(e=void 0),this._$AL.set(r,e)),i===!0&&this._$Em!==r&&(this._$Eq??=new Set).add(r))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let r=this.scheduleUpdate();return r!=null&&await r,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[i,s]of this._$Ep)this[i]=s;this._$Ep=void 0}let n=this.constructor.elementProperties;if(n.size>0)for(let[i,s]of n){let{wrapped:o}=s,l=this[i];o!==!0||this._$AL.has(i)||l===void 0||this.C(i,void 0,s,l)}}let r=!1,e=this._$AL;try{r=this.shouldUpdate(e),r?(this.willUpdate(e),this._$EO?.forEach(n=>n.hostUpdate?.()),this.update(e)):this._$EM()}catch(n){throw r=!1,this._$EM(),n}r&&this._$AE(e)}willUpdate(r){}_$AE(r){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(r)),this.updated(r)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(r){return!0}update(r){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(r){}firstUpdated(r){}};Y.elementStyles=[],Y.shadowRootOptions={mode:"open"},Y[Ne("elementProperties")]=new Map,Y[Ne("finalized")]=new Map,Pn?.({ReactiveElement:Y}),(Ve.reactiveElementVersions??=[]).push("2.1.2");var ht=globalThis,Ht=t=>t,Je=ht.trustedTypes,Jt=Je?Je.createPolicy("lit-html",{createHTML:t=>t}):void 0,gt="$lit$",X=`lit$${Math.random().toFixed(9).slice(2)}$`,ft="?"+X,jn=`<${ft}>`,me=document,je=()=>me.createComment(""),Be=t=>t===null||typeof t!="object"&&typeof t!="function",vt=Array.isArray,Yt=t=>vt(t)||typeof t?.[Symbol.iterator]=="function",mt=`[ 	
\f\r]`,Pe=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,zt=/-->/g,Kt=/>/g,pe=RegExp(`>|${mt}(?:([^\\s"'>=/]+)(${mt}*=${mt}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),Wt=/'/g,Gt=/"/g,Xt=/^(?:script|style|textarea|title)$/i,bt=t=>(r,...e)=>({_$litType$:t,strings:r,values:e}),a=bt(1),yt=bt(2),Gi=bt(3),L=Symbol.for("lit-noChange"),d=Symbol.for("lit-nothing"),Qt=new WeakMap,ue=me.createTreeWalker(me,129);function Zt(t,r){if(!vt(t)||!t.hasOwnProperty("raw"))throw Error("invalid template strings array");return Jt!==void 0?Jt.createHTML(r):r}var er=(t,r)=>{let e=t.length-1,n=[],i,s=r===2?"<svg>":r===3?"<math>":"",o=Pe;for(let l=0;l<e;l++){let c=t[l],m,x,f=-1,h=0;for(;h<c.length&&(o.lastIndex=h,x=o.exec(c),x!==null);)h=o.lastIndex,o===Pe?x[1]==="!--"?o=zt:x[1]!==void 0?o=Kt:x[2]!==void 0?(Xt.test(x[2])&&(i=RegExp("</"+x[2],"g")),o=pe):x[3]!==void 0&&(o=pe):o===pe?x[0]===">"?(o=i??Pe,f=-1):x[1]===void 0?f=-2:(f=o.lastIndex-x[2].length,m=x[1],o=x[3]===void 0?pe:x[3]==='"'?Gt:Wt):o===Gt||o===Wt?o=pe:o===zt||o===Kt?o=Pe:(o=pe,i=void 0);let y=o===pe&&t[l+1].startsWith("/>")?" ":"";s+=o===Pe?c+jn:f>=0?(n.push(m),c.slice(0,f)+gt+c.slice(f)+X+y):c+X+(f===-2?l:y)}return[Zt(t,s+(t[e]||"<?>")+(r===2?"</svg>":r===3?"</math>":"")),n]},Me=class t{constructor({strings:r,_$litType$:e},n){let i;this.parts=[];let s=0,o=0,l=r.length-1,c=this.parts,[m,x]=er(r,e);if(this.el=t.createElement(m,n),ue.currentNode=this.el.content,e===2||e===3){let f=this.el.content.firstChild;f.replaceWith(...f.childNodes)}for(;(i=ue.nextNode())!==null&&c.length<l;){if(i.nodeType===1){if(i.hasAttributes())for(let f of i.getAttributeNames())if(f.endsWith(gt)){let h=x[o++],y=i.getAttribute(f).split(X),k=/([.?@])?(.*)/.exec(h);c.push({type:1,index:s,name:k[2],strings:y,ctor:k[1]==="."?Ke:k[1]==="?"?We:k[1]==="@"?Ge:ge}),i.removeAttribute(f)}else f.startsWith(X)&&(c.push({type:6,index:s}),i.removeAttribute(f));if(Xt.test(i.tagName)){let f=i.textContent.split(X),h=f.length-1;if(h>0){i.textContent=Je?Je.emptyScript:"";for(let y=0;y<h;y++)i.append(f[y],je()),ue.nextNode(),c.push({type:2,index:++s});i.append(f[h],je())}}}else if(i.nodeType===8)if(i.data===ft)c.push({type:2,index:s});else{let f=-1;for(;(f=i.data.indexOf(X,f+1))!==-1;)c.push({type:7,index:s}),f+=X.length-1}s++}}static createElement(r,e){let n=me.createElement("template");return n.innerHTML=r,n}};function he(t,r,e=t,n){if(r===L)return r;let i=n!==void 0?e._$Co?.[n]:e._$Cl,s=Be(r)?void 0:r._$litDirective$;return i?.constructor!==s&&(i?._$AO?.(!1),s===void 0?i=void 0:(i=new s(t),i._$AT(t,e,n)),n!==void 0?(e._$Co??=[])[n]=i:e._$Cl=i),i!==void 0&&(r=he(t,i._$AS(t,r.values),i,n)),r}var ze=class{constructor(r,e){this._$AV=[],this._$AN=void 0,this._$AD=r,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(r){let{el:{content:e},parts:n}=this._$AD,i=(r?.creationScope??me).importNode(e,!0);ue.currentNode=i;let s=ue.nextNode(),o=0,l=0,c=n[0];for(;c!==void 0;){if(o===c.index){let m;c.type===2?m=new we(s,s.nextSibling,this,r):c.type===1?m=new c.ctor(s,c.name,c.strings,this,r):c.type===6&&(m=new Qe(s,this,r)),this._$AV.push(m),c=n[++l]}o!==c?.index&&(s=ue.nextNode(),o++)}return ue.currentNode=me,i}p(r){let e=0;for(let n of this._$AV)n!==void 0&&(n.strings!==void 0?(n._$AI(r,n,e),e+=n.strings.length-2):n._$AI(r[e])),e++}},we=class t{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(r,e,n,i){this.type=2,this._$AH=d,this._$AN=void 0,this._$AA=r,this._$AB=e,this._$AM=n,this.options=i,this._$Cv=i?.isConnected??!0}get parentNode(){let r=this._$AA.parentNode,e=this._$AM;return e!==void 0&&r?.nodeType===11&&(r=e.parentNode),r}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(r,e=this){r=he(this,r,e),Be(r)?r===d||r==null||r===""?(this._$AH!==d&&this._$AR(),this._$AH=d):r!==this._$AH&&r!==L&&this._(r):r._$litType$!==void 0?this.$(r):r.nodeType!==void 0?this.T(r):Yt(r)?this.k(r):this._(r)}O(r){return this._$AA.parentNode.insertBefore(r,this._$AB)}T(r){this._$AH!==r&&(this._$AR(),this._$AH=this.O(r))}_(r){this._$AH!==d&&Be(this._$AH)?this._$AA.nextSibling.data=r:this.T(me.createTextNode(r)),this._$AH=r}$(r){let{values:e,_$litType$:n}=r,i=typeof n=="number"?this._$AC(r):(n.el===void 0&&(n.el=Me.createElement(Zt(n.h,n.h[0]),this.options)),n);if(this._$AH?._$AD===i)this._$AH.p(e);else{let s=new ze(i,this),o=s.u(this.options);s.p(e),this.T(o),this._$AH=s}}_$AC(r){let e=Qt.get(r.strings);return e===void 0&&Qt.set(r.strings,e=new Me(r)),e}k(r){vt(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,n,i=0;for(let s of r)i===e.length?e.push(n=new t(this.O(je()),this.O(je()),this,this.options)):n=e[i],n._$AI(s),i++;i<e.length&&(this._$AR(n&&n._$AB.nextSibling,i),e.length=i)}_$AR(r=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);r!==this._$AB;){let n=Ht(r).nextSibling;Ht(r).remove(),r=n}}setConnected(r){this._$AM===void 0&&(this._$Cv=r,this._$AP?.(r))}},ge=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(r,e,n,i,s){this.type=1,this._$AH=d,this._$AN=void 0,this.element=r,this.name=e,this._$AM=i,this.options=s,n.length>2||n[0]!==""||n[1]!==""?(this._$AH=Array(n.length-1).fill(new String),this.strings=n):this._$AH=d}_$AI(r,e=this,n,i){let s=this.strings,o=!1;if(s===void 0)r=he(this,r,e,0),o=!Be(r)||r!==this._$AH&&r!==L,o&&(this._$AH=r);else{let l=r,c,m;for(r=s[0],c=0;c<s.length-1;c++)m=he(this,l[n+c],e,c),m===L&&(m=this._$AH[c]),o||=!Be(m)||m!==this._$AH[c],m===d?r=d:r!==d&&(r+=(m??"")+s[c+1]),this._$AH[c]=m}o&&!i&&this.j(r)}j(r){r===d?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,r??"")}},Ke=class extends ge{constructor(){super(...arguments),this.type=3}j(r){this.element[this.name]=r===d?void 0:r}},We=class extends ge{constructor(){super(...arguments),this.type=4}j(r){this.element.toggleAttribute(this.name,!!r&&r!==d)}},Ge=class extends ge{constructor(r,e,n,i,s){super(r,e,n,i,s),this.type=5}_$AI(r,e=this){if((r=he(this,r,e,0)??d)===L)return;let n=this._$AH,i=r===d&&n!==d||r.capture!==n.capture||r.once!==n.once||r.passive!==n.passive,s=r!==d&&(n===d||i);i&&this.element.removeEventListener(this.name,this,n),s&&this.element.addEventListener(this.name,this,r),this._$AH=r}handleEvent(r){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,r):this._$AH.handleEvent(r)}},Qe=class{constructor(r,e,n){this.element=r,this.type=6,this._$AN=void 0,this._$AM=e,this.options=n}get _$AU(){return this._$AM._$AU}_$AI(r){he(this,r)}},tr={M:gt,P:X,A:ft,C:1,L:er,R:ze,D:Yt,V:he,I:we,H:ge,N:We,U:Ge,B:Ke,F:Qe},Bn=ht.litHtmlPolyfillSupport;Bn?.(Me,we),(ht.litHtmlVersions??=[]).push("3.3.3");var rr=(t,r,e)=>{let n=e?.renderBefore??r,i=n._$litPart$;if(i===void 0){let s=e?.renderBefore??null;n._$litPart$=i=new we(r.insertBefore(je(),s),s,void 0,e??{})}return i._$AI(t),i};var xt=globalThis,w=class extends Y{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let r=super.createRenderRoot();return this.renderOptions.renderBefore??=r.firstChild,r}update(r){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(r),this._$Do=rr(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return L}};w._$litElement$=!0,w.finalized=!0,xt.litElementHydrateSupport?.({LitElement:w});var Mn=xt.litElementPolyfillSupport;Mn?.({LitElement:w});(xt.litElementVersions??=[]).push("4.2.2");var C=t=>(r,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(t,r)}):customElements.define(t,r)};var In={attribute:!0,type:String,converter:De,reflect:!1,hasChanged:He},Ln=(t=In,r,e)=>{let{kind:n,metadata:i}=e,s=globalThis.litPropertyMetadata.get(i);if(s===void 0&&globalThis.litPropertyMetadata.set(i,s=new Map),n==="setter"&&((t=Object.create(t)).wrapped=!0),s.set(e.name,t),n==="accessor"){let{name:o}=e;return{set(l){let c=r.get.call(this);r.set.call(this,l),this.requestUpdate(o,c,t,!0,l)},init(l){return l!==void 0&&this.C(o,void 0,t,l),l}}}if(n==="setter"){let{name:o}=e;return function(l){let c=this[o];r.call(this,l),this.requestUpdate(o,c,t,!0,l)}}throw Error("Unsupported decorator location: "+n)};function v(t){return(r,e)=>typeof e=="object"?Ln(t,r,e):((n,i,s)=>{let o=i.hasOwnProperty(s);return i.constructor.createProperty(s,n),o?Object.getOwnPropertyDescriptor(i,s):void 0})(t,r,e)}function b(t){return v({...t,state:!0,attribute:!1})}var fe=(t,r,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof r!="object"&&Object.defineProperty(t,r,e),e);function nr(t,r){return(e,n,i)=>{let s=o=>o.renderRoot?.querySelector(t)??null;if(r){let{get:o,set:l}=typeof n=="object"?e:i??(()=>{let c=Symbol();return{get(){return this[c]},set(m){this[c]=m}}})();return fe(e,n,{get(){let c=o.call(this);return c===void 0&&(c=s(this),(c!==null||this.hasUpdated)&&l.call(this,c)),c}})}return fe(e,n,{get(){return s(this)}})}}var T=_`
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
  /* Inside an accent fill an accent ring would not show. */
  .primary:focus-visible { outline-offset: 2px; }
  .mono { font-family: var(--font-mono); font-size: var(--text-mono-size); }
  .muted { color: var(--ink-muted); }
  .meta { font-size: var(--text-meta-size); color: var(--ink-subtle); }
`,ne=_`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var ve=class extends w{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};ve.styles=[T,ne,_`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],p([v()],ve.prototype,"text",2),p([v({type:Boolean,reflect:!0,attribute:"on-sidebar"})],ve.prototype,"onSidebar",2),ve=p([C("erpl-section-label")],ve);var ie=class extends Event{constructor(r,e,n,i){super("context-request",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e,this.callback=n,this.subscribe=i??!1}};var $e=class{constructor(r,e,n,i){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(s,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=s,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(s,o)),this.unsubscribe=o},this.host=r,e.context!==void 0){let s=e;this.context=s.context,this.callback=s.callback,this.subscribe=s.subscribe??!1}else this.context=e,this.callback=n,this.subscribe=i??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new ie(this.context,this.host,this.t,this.subscribe))}};var Ye=class{get value(){return this.o}set value(r){this.setValue(r)}setValue(r,e=!1){let n=e||!Object.is(r,this.o);this.o=r,n&&this.updateObservers()}constructor(r){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:n}]of this.subscriptions)e(this.o,n)},r!==void 0&&(this.value=r)}addCallback(r,e,n){if(!n)return void r(this.value);this.subscriptions.has(r)||this.subscriptions.set(r,{disposer:()=>{this.subscriptions.delete(r)},consumerHost:e});let{disposer:i}=this.subscriptions.get(r);r(this.value,i)}clearCallbacks(){this.subscriptions.clear()}};var wt=class extends Event{constructor(r,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e}},_e=class extends Ye{constructor(r,e,n){super(e.context!==void 0?e.initialValue:n),this.onContextRequest=i=>{if(i.context!==this.context)return;let s=i.contextTarget??i.composedPath()[0];s!==this.host&&(i.stopPropagation(),this.addCallback(i.callback,s,i.subscribe))},this.onProviderRequest=i=>{if(i.context!==this.context||(i.contextTarget??i.composedPath()[0])===this.host)return;let s=new Set;for(let[o,{consumerHost:l}]of this.subscriptions)s.has(o)||(s.add(o),l.dispatchEvent(new ie(this.context,l,o,!0)));i.stopPropagation()},this.host=r,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new wt(this.context,this.host))}};function $t({context:t}){return(r,e)=>{let n=new WeakMap;if(typeof e=="object")return{get(){return r.get.call(this)},set(i){return n.get(this).setValue(i),r.set.call(this,i)},init(i){return n.set(this,new _e(this,{context:t,initialValue:i})),i}};{r.constructor.addInitializer((o=>{n.set(o,new _e(o,{context:t}))}));let i=Object.getOwnPropertyDescriptor(r,e),s;if(i===void 0){let o=new WeakMap;s={get(){return o.get(this)},set(l){n.get(this).setValue(l),o.set(this,l)},configurable:!0,enumerable:!0}}else{let o=i.set;s={...i,set(l){n.get(this).setValue(l),o?.call(this,l)}}}return void Object.defineProperty(r,e,s)}}}function N({context:t,subscribe:r}){return(e,n)=>{typeof n=="object"?n.addInitializer((function(){new $e(this,{context:t,callback:i=>{e.set.call(this,i)},subscribe:r})})):e.constructor.addInitializer((i=>{new $e(i,{context:t,callback:s=>{i[n]=s},subscribe:r})}))}}var se=["used-by","depends-on","downstream","lineage","drivers"],kt=["graph","table"],_t={name:"discover"};function Fn(t){let[r="",e=""]=t.split("?",2),n=new URLSearchParams(e),i;try{i=r.split("/").filter(Boolean).map(decodeURIComponent)}catch{return _t}let[s,o,l]=i;if(i.length===0){let c=n.get("domain");return c?{name:"discover",domain:c}:_t}if(s==="admin"&&i.length===2&&(o==="sync"||o==="feed"))return{name:o};if(s==="curate"&&o&&i.length===2)return{name:"curate",id:o};if(s==="entity"&&o&&i.length===2)return{name:"entity",id:o};if(s==="entity"&&o&&i.length===3&&l==="relate"){let c=se.find(x=>x===n.get("lens")),m=kt.find(x=>x===n.get("view"));return{name:"relate",id:o,...c&&{lens:c},...m&&{view:m}}}return _t}function P(t){switch(t.name){case"discover":return t.domain?`/?${new URLSearchParams({domain:t.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(t.id)}`;case"relate":{let r=new URLSearchParams({...t.lens&&{lens:t.lens},...t.view&&{view:t.view}}).toString();return`/entity/${encodeURIComponent(t.id)}/relate${r&&`?${r}`}`}case"curate":return`/curate/${encodeURIComponent(t.id)}`;case"sync":return"/admin/sync";case"feed":return"/admin/feed"}}var Xe=class{constructor(r=window){this.win=r;this.listeners=new Set;this.onPopState=()=>this.show(this.address());this.current=this.address(),r.addEventListener("popstate",this.onPopState)}get route(){return this.current}navigate(r,{replace:e=!1}={}){this.win.history[e?"replaceState":"pushState"](null,"",P(r)),this.show(r)}subscribe(r){return this.listeners.add(r),()=>this.listeners.delete(r)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return Fn(this.win.location.pathname+this.win.location.search)}show(r){this.current=r;for(let e of this.listeners)e(r)}};var qn=/^(\d{4}-\d\d-\d\d)[ T](\d\d:\d\d(?::\d\d(?:\.\d+)?)?)Z?$/;function be(t){let r=qn.exec(t??"");if(!r)return null;let e=new Date(`${r[1]}T${r[2].slice(0,8)}Z`);return Number.isNaN(e.getTime())?null:e}var Ze=t=>String(t).padStart(2,"0");function Vn(t){return new Intl.DateTimeFormat("en-GB",{timeZoneName:"short"}).formatToParts(t).find(e=>e.type==="timeZoneName")?.value??""}function Ie(t){let r=be(t);return r?`${Ze(r.getHours())}:${Ze(r.getMinutes())} ${Vn(r)}`:t??""}function Z(t){let r=be(t);return r?`${`${r.getFullYear()}-${Ze(r.getMonth()+1)}-${Ze(r.getDate())}`} ${Ie(t)}`:t??""}function et(t,r){let e=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate()),n=Math.round((e(r)-e(t))/864e5);return n===0?"today":n===1?"yesterday":n>1&&n<=7?`${n} days ago`:new Date(e(t)).toISOString().slice(0,10)}function ir(t){return["changed","added","removed","unchanged"].filter(e=>(t[e]??0)>0).map(e=>`${t[e]} ${e}`).join(" · ")||"No changes"}var Hn={uses:"uses",uses_iobj:"uses",unit_of:"Unit",exception_ref:"Exception aggregation reference",hcpr_input:"Input",reference:"Reference characteristic",noncumulative_flow:"Non-cumulative flow",trfn_lookup:"Lookup",lineage:"Data flow",xref:"Cross-reference","elem-provider":"Query provider",fk:"Foreign key"};function tt(t){let r=t.replace(/[_-]+/g," ");return Hn[t]??r.charAt(0).toUpperCase()+r.slice(1)}var Ct="erpl-navigate";function F(t,r){t.dispatchEvent(new CustomEvent(Ct,{detail:{route:r},bubbles:!0,composed:!0}))}function B(t,r,e){r.button!==0||r.metaKey||r.ctrlKey||r.shiftKey||r.altKey||(r.preventDefault(),F(t,e))}var O=Symbol.for("erpl-adt-transport");var Jn=["ABAP","DDIC","CDS","BW"],zn=t=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${yt`<path d=${t} />`}</svg>`,Tt={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},W=class extends w{constructor(){super(...arguments);this.route={name:"discover"};this.failure="";this.request=0;this.onFocus=()=>void this.load()}connectedCallback(){super.connectedCallback(),window.addEventListener("focus",this.onFocus)}disconnectedCallback(){window.removeEventListener("focus",this.onFocus),super.disconnectedCallback()}updated(e){e.has("transport")&&(this.stats=void 0,this.types=void 0,this.failure=""),(e.has("transport")||e.has("route"))&&this.load()}async load(){let e=this.transport,n=++this.request;if(e)try{let[i,s]=await Promise.all([e.stats(),e.objectTypes()]);if(n!==this.request)return;this.stats=i,this.types=s,this.failure=""}catch(i){if(n!==this.request)return;this.failure=i instanceof Error?i.message:String(i)}}render(){let{route:e,stats:n}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${yt`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:Tt.discover,current:e.name==="entity"||e.name==="discover"&&!e.domain,count:n?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:Tt.sync,current:e.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:Tt.feed,current:e.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${Jn.map(i=>{let s=this.count(i);return this.link({name:"discover",domain:i},i,{current:e.name==="discover"&&e.domain===i,count:s,empty:s===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(n=>n.domain===e).reduce((n,i)=>n+i.count,0)}link(e,n,i){return a`<a
      href=${P(e)}
      class=${i.empty?"empty":""}
      aria-current=${i.current?"page":d}
      @click=${s=>B(this,s,e)}
    >
      ${i.icon?zn(i.icon):d}
      <span class="label">${n}</span>
      ${i.count===void 0?d:a`<span class="count">${i.count}</span>`}
      ${i.extra??d}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return d;let n=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${n} title=${n}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return d;let{systemSid:e,systemSids:n,schemaVersion:i,cacheSyncedAt:s}=this.stats,o=[e??(n.length>1?`${n.length} systems`:""),i?`schema v${i}`:"",s?`synced ${Ie(s)}`:""].filter(Boolean);return o.length===0?d:a`<footer title=${s?Z(s):d}>${o.join(" · ")}</footer>`}};W.styles=[T,_`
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
    `],p([N({context:O,subscribe:!0}),v({attribute:!1})],W.prototype,"transport",2),p([v({attribute:!1})],W.prototype,"route",2),p([b()],W.prototype,"stats",2),p([b()],W.prototype,"types",2),p([b()],W.prototype,"failure",2),W=p([C("erpl-sidebar")],W);var ee={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},ke=t=>(...r)=>({_$litDirective$:t,values:r}),oe=class{constructor(r){}get _$AU(){return this._$AM._$AU}_$AT(r,e,n){this._$Ct=r,this._$AM=e,this._$Ci=n}_$AS(r,e){return this.update(r,e)}update(r,e){return this.render(...e)}};var{I:Kn}=tr,sr=t=>t;var ar=t=>t.strings===void 0,or=()=>document.createComment(""),Ce=(t,r,e)=>{let n=t._$AA.parentNode,i=r===void 0?t._$AB:r._$AA;if(e===void 0){let s=n.insertBefore(or(),i),o=n.insertBefore(or(),i);e=new Kn(s,o,t,t.options)}else{let s=e._$AB.nextSibling,o=e._$AM,l=o!==t;if(l){let c;e._$AQ?.(t),e._$AM=t,e._$AP!==void 0&&(c=t._$AU)!==o._$AU&&e._$AP(c)}if(s!==i||l){let c=e._$AA;for(;c!==s;){let m=sr(c).nextSibling;sr(n).insertBefore(c,i),c=m}}}return e},ae=(t,r,e=t)=>(t._$AI(r,e),t),Wn={},Te=(t,r=Wn)=>t._$AH=r,lr=t=>t._$AH,rt=t=>{t._$AR(),t._$AA.remove()};var St=ke(class extends oe{constructor(t){if(super(t),t.type!==ee.PROPERTY&&t.type!==ee.ATTRIBUTE&&t.type!==ee.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!ar(t))throw Error("`live` bindings can only contain a single expression")}render(t){return t}update(t,[r]){if(r===L||r===d)return r;let e=t.element,n=t.name;if(t.type===ee.PROPERTY){if(r===e[n])return L}else if(t.type===ee.BOOLEAN_ATTRIBUTE){if(!!r===e.hasAttribute(n))return L}else if(t.type===ee.ATTRIBUTE&&e.getAttribute(n)===r+"")return L;return Te(t),r}});var le=class extends w{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:d}
      </div>
      <slot name="actions"></slot>
    </div>`}};le.styles=[T,_`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],p([v()],le.prototype,"title",2),p([v()],le.prototype,"subtitle",2),p([v({type:Boolean,reflect:!0})],le.prototype,"entity",2),le=p([C("erpl-page-header")],le);var Se=class extends w{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};Se.styles=[T,_`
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
    `],p([v({reflect:!0})],Se.prototype,"kind",2),Se=p([C("erpl-pill")],Se);var Rt=["Public","Internal","Confidential"],Gn=["definition","owner","lob","confidentiality"],Qn=t=>Rt.find(r=>r.toLowerCase()===t.toLowerCase())??t,Yn=t=>({definition:t.bizDefinition??"",owner:t.bizOwner??"",lob:t.bizLob??"",confidentiality:Qn(t.bizConfidentiality??"")}),cr=t=>t instanceof Error?t.message:String(t),q=class extends w{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error=""}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:n}=this;if(this.entity=void 0,this.saving=!1,this.error="",!e||!n)return;let i=()=>e===this.transport&&n===this.entityId;try{let s=await e.getEntity(n);if(!i())return;s&&(this.initial=this.draft=Yn(s)),this.entity=s}catch(s){i()&&(this.error=cr(s))}}changes(){let e={};for(let n of Gn){let i=this.draft[n].trim();i!==this.initial[n].trim()&&(e[n]=i)}return e}back(){F(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:n,entityId:i}=this,s=this.changes();if(!(!n||this.saving||Object.keys(s).length===0)){this.saving=!0,this.error="";try{await n.annotate(i,s),i===this.entityId&&this.back()}catch(o){i===this.entityId&&(this.error=`Save failed: ${cr(o)}`)}finally{i===this.entityId&&(this.saving=!1)}}}edit(e){return n=>{this.draft={...this.draft,[e]:n.target.value}}}line(e,n){return a`<div>
      <label for=${e}>${n}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${St(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,n=["",...Rt,...e&&!Rt.includes(e)?[e]:[]];return a`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit("confidentiality")}>
        ${n.map(i=>a`<option value=${i}>${i||"(unset)"}</option>`)}
      </select>
    </div>`}renderForm(){let e=Object.keys(this.changes()).length>0;return a`<form @submit=${this.save}>
      <div class="panel">
        <div>
          <label for="definition">Definition</label>
          <textarea
            id="definition"
            name="definition"
            rows="4"
            .value=${St(this.draft.definition)}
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
    </form>`}render(){let{entity:e}=this,n=e?[e.domain,e.objectType,e.technicalName].join(" · "):"";return a`
      ${e?a`<erpl-page-header entity title=${e.displayName||e.technicalName} subtitle=${n}>
            </erpl-page-header>
            ${this.renderForm()}`:d}
      ${e===null?a`<p class="muted">Entity not found</p>`:d}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.transport&&this.entityId&&e===void 0&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};q.styles=[T,_`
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
    `],p([v({attribute:"entity-id"})],q.prototype,"entityId",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],q.prototype,"transport",2),p([b()],q.prototype,"entity",2),p([b()],q.prototype,"initial",2),p([b()],q.prototype,"draft",2),p([b()],q.prototype,"saving",2),p([b()],q.prototype,"error",2),q=p([C("erpl-curate")],q);var nt=ke(class extends oe{constructor(){super(...arguments),this.key=d}render(t,r){return this.key=t,r}update(t,[r,e]){return r!==this.key&&(Te(t),this.key=r),e}});var dr=(t,r,e)=>{let n=new Map;for(let i=r;i<=e;i++)n.set(t[i],i);return n},pr=ke(class extends oe{constructor(t){if(super(t),t.type!==ee.CHILD)throw Error("repeat() can only be used in text expressions")}dt(t,r,e){let n;e===void 0?e=r:r!==void 0&&(n=r);let i=[],s=[],o=0;for(let l of t)i[o]=n?n(l,o):o,s[o]=e(l,o),o++;return{values:s,keys:i}}render(t,r,e){return this.dt(t,r,e).values}update(t,[r,e,n]){let i=lr(t),{values:s,keys:o}=this.dt(r,e,n);if(!Array.isArray(i))return this.ut=o,s;let l=this.ut??=[],c=[],m,x,f=0,h=i.length-1,y=0,k=s.length-1;for(;f<=h&&y<=k;)if(i[f]===null)f++;else if(i[h]===null)h--;else if(l[f]===o[y])c[y]=ae(i[f],s[y]),f++,y++;else if(l[h]===o[k])c[k]=ae(i[h],s[k]),h--,k--;else if(l[f]===o[k])c[k]=ae(i[f],s[k]),Ce(t,c[k+1],i[f]),f++,k--;else if(l[h]===o[y])c[y]=ae(i[h],s[y]),Ce(t,i[f],i[h]),h--,y++;else if(m===void 0&&(m=dr(o,y,k),x=dr(l,f,h)),m.has(l[f]))if(m.has(l[h])){let E=x.get(o[y]),z=E!==void 0?i[E]:null;if(z===null){let re=Ce(t,i[f]);ae(re,s[y]),c[y]=re}else c[y]=ae(z,s[y]),Ce(t,i[f],z),i[E]=null;y++}else rt(i[h]),h--;else rt(i[f]),f++;for(;y<=k;){let E=Ce(t,c[k+1]);ae(E,s[y]),c[y++]=E}for(;f<=h;){let E=i[f++];E!==null&&rt(E)}return this.ut=o,Te(t,c),L}});var G=class extends w{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let n=new Set(this.open);n.delete(e)||n.add(e),this.open=n}cells(e,n=""){return e.map((i,s)=>a`<div class="cell ${n}" style="flex-grow:${this.columns?.[s]??1}">${i}</div>`)}renderRow(e,n,i){let s=e.detail!==void 0&&e.detail!==null,o=s&&this.open.has(n),l=s?()=>this.toggle(n):e.onClick,c=m=>{m.target!==m.currentTarget||m.key!=="Enter"&&m.key!==" "||(m.preventDefault(),l?.())};return a`<div class="item">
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
    </div>`}render(){let e=this.rows.some(n=>n.detail!==void 0&&n.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${e?a`<span class="chevron"></span>`:d}
            ${this.cells(this.header.map(n=>n.toUpperCase()),"caps")}
          </div>`:d}
      ${pr(this.rows,(n,i)=>n.id??`#${i}`,(n,i)=>this.renderRow(n,n.id??`#${i}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:d}
    `}};G.styles=[T,ne,_`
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
    </dl>`}};Re.styles=[T,_`
      dl { display: grid; grid-template-columns: var(--kv-key-width, 160px) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
    `],p([v({attribute:!1})],Re.prototype,"entries",2),Re=p([C("erpl-kv-table")],Re);var ye=t=>t.filter(r=>r.value!==null&&r.value!==void 0&&r.value!=="");function it(t,r){return t===null?null:t?r?`Yes (${r})`:"Yes":"No"}function At(t){return t.constant!==null?`constant '${t.constant}'`:t.source??(t.isNull?"null":"")}function ur(t){let r=Array.from({length:Math.max(t.leftFields.length,t.rightFields.length)},(n,i)=>`${t.leftFields[i]??"?"} = ${t.rightFields[i]??"?"}`).join(", "),e=Object.entries(t.properties).map(([n,i])=>`${n} ${i}`);return[r,...e].filter(Boolean).join(" · ")}function Ae(t,r){return t?r?a`${t} (${r})`:t:null}function mr(t,r){return[t.formula,t.constant!==null?`constant '${t.constant}'`:null,t.lookupObject!==null?a`${["lookup",t.lookupType].filter(Boolean).join(" ")} ${r(t.lookupObject)}`:null,[t.routineClass,t.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((n,i)=>a`${i?" · ":""}${n}`)}function hr(t){return[t.kind,[t.className,t.method].filter(Boolean).join("=>"),t.field].filter(Boolean).join(" · ")}function gr(t,{block:r,name:e}){let n=ye([{label:"Type",value:t.type},{label:"Source",value:Ae(e(t.sourceName),t.sourceType),mono:!0},{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Target",value:Ae(e(t.targetName),t.targetType),mono:!0},{label:"Update mode",value:t.updateMode},{label:"Semantic group",value:t.semanticGroup.join(", "),mono:!0},{label:"Filter routine",value:t.filterRoutine,mono:!0},...t.settings.map(([s,o])=>({label:s,value:o,mono:!0})),{label:"Program flow",value:t.flow.join(" → ")}]),i=t.filters.map((s,o)=>({id:`filter-${o}`,cells:[a`<span class="mono">${s.field}</span>`,a`<span class="mono">${s.condition}</span>`,s.selected?"Yes":""],detail:s.routine?a`<pre class="mono" style="margin:0;overflow-x:auto">${s.routine}</pre>`:void 0}));return[r("dtp","Data transfer process",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`),i.length?r("dtp-filters","Filters",a`<erpl-divided-table
          .header=${["Field","Selection","Selected"]}
          .columns=${[2,4,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}function fr(t,{block:r}){let e=ye([{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Type",value:t.type},{label:"Delta process",value:t.deltaProcess,mono:!0},{label:"Application component",value:t.applicationComponent,mono:!0},{label:"Adapter",value:t.adapter,mono:!0},...t.delta.map(([s,o])=>({label:s,value:o,mono:!0}))]),n=t.segments.map(s=>({id:s.id,cells:[a`<span class="mono">${s.id}</span>`,s.description,[s.psaVersion&&`PSA version ${s.psaVersion}`,(s.dateFrom||s.dateTo)&&`valid ${s.dateFrom??""} – ${s.dateTo??""}`,s.language&&`language ${s.language}`].filter(Boolean).join(" · ")]})),i=t.fields.map(s=>({id:s.name,cells:[a`<span class="mono">${s.name}</span>`,s.dataType,a`<span class="mono">${s.conversion}</span>`,s.transfer===null?"":s.transfer?"Yes":"No"]}));return[r("rsds","DataSource",a`<erpl-kv-table .entries=${e}></erpl-kv-table>`),n.length?r("segments","Segments",a`<erpl-divided-table
          .header=${["Segment","Description","Technical"]}
          .columns=${[1,2,4]}
          .rows=${n}
        ></erpl-divided-table>`):d,i.length?r("rsds-fields","Transfer and conversion",a`<erpl-divided-table
          .header=${["Field","Type","Conversion","Transfer"]}
          .columns=${[3,1,1,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}var Xn={rows:"Rows",columns:"Columns",free:"Free"},Zn={CharacteristicValue:"characteristic value",HierarchyNodes:"hierarchy nodes",Hierarchy:"hierarchy",Formula:"formula",Text:"text",SingleValue:"single value",SeveralSingleValues:"several single values",Interval:"interval",SelectionOption:"selection option",Optional:"optional",Mandatory:"mandatory",MandatoryWithInitial:"mandatory, initial allowed",UserEntry:"manual entry",SAPExit:"SAP exit",CustomerExit:"customer exit",ReplacementPath:"replacement path",Authorization:"authorization"},vr=(...t)=>t.filter(Boolean).map(r=>Zn[r]??r).join(" · "),xe=t=>a`<span class="mono">${t}</span>`,ei=(t,{name:r})=>({id:t.name,cells:[a`<div class="mono">${t.name}</div>${t.description?a`<div class="meta">${t.description}</div>`:d}`,xe(r(t.infoObject)),vr(t.type,t.represents),vr(t.inputType,t.processing),xe(t.defaults.join(", "))]});function br(t,r){let{block:e,name:n}=r,i=(s,o,l,c,m)=>m.length?e(s,o,a`<erpl-divided-table
          .header=${l}
          .columns=${c}
          .rows=${m}
        ></erpl-divided-table>`):d;return[e("query","Query",a`<erpl-kv-table
      .entries=${t.infoProvider?[{label:"Provider",value:n(t.infoProvider),mono:!0}]:[]}
    ></erpl-kv-table>`),i("axes","Rows, columns, free characteristics",["Axis","Characteristic","Description"],[1,3,4],t.characteristics.map(s=>({id:`${s.axis}/${s.name}`,cells:[Xn[s.axis],xe(s.structure?s.name:n(s.name)),s.title]}))),i("filters","Filters and default values",["Characteristic","Selection","Kind"],[2,5,1],t.filters.map((s,o)=>({id:`${o}/${s.name}`,cells:[xe(n(s.name)),xe(s.condition),s.kind]}))),i("variables","Variables",["Variable","InfoObject","Type","Entry","Default"],[6,5,5,5,3],t.variables.map(s=>ei(s,r))),i("keyfigures","Key figures",["Key figure","Kind","Definition"],[6,3,10],t.keyFigures.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.name,s.kind,xe(s.exception&&!s.definition?.includes("[exception")?`${s.definition??""} [exception: ${s.exception}]`:s.definition)]}))),i("conditions","Conditions and exceptions",["Name","Kind","Rule"],[3,2,4],t.conditions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.name,s.active?s.kind:`${s.kind} (inactive)`,xe(s.rules.join("; "))]})))]}var st=()=>({refs:new Map,inputs:new Map});var ti=new Set(["lineage","xref","elem-provider"]);async function yr(t){let r=await t(),e=[...r.edges];for(;r.nextCursor!==null;)r=await t(r.nextCursor),e.push(...r.edges);return e}async function xr(t,r){let e=st(),{id:n,bw:i}=r,s=i&&(i.query||i.trfn||i.dtp);if(!i||!(i.infoObject||i.hcpr||s))return e;let o=async()=>{let c=await yr(m=>t.edgesFrom(n,{maxResults:500,cursor:m}));for(let m of c)m.resolution==="resolved"&&m.toTechnicalName&&e.refs.set(m.toTechnicalName,m.toId)},l=async()=>{let c=await yr(m=>t.whereUsed(n,{maxResults:500,cursor:m}));for(let m of c)m.fromTechnicalName&&(m.kind==="hcpr_input"?e.inputs.set(m.fromTechnicalName,m.fromId):s&&ti.has(m.kind)&&e.refs.set(m.fromTechnicalName,m.fromId))};return await Promise.allSettled([o(),i.hcpr||s?l():Promise.resolve()]),e}var ri=200,ni={NAV:"navigation",DIS:"display"},Q=class extends w{constructor(){super(...arguments);this.references=st();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:n}=this;if(this.references=st(),!e||!n)return;let i=await xr(n,e);e===this.entity&&n===this.transport&&(this.references=i)}name(e,n=this.references.refs){if(!e)return e;let i=n.get(e);if(!i)return e;let s={name:"entity",id:i};return a`<a href=${P(s)} @click=${o=>B(this,o,s)}>${e}</a>`}block(e,n,i){return a`<section data-block=${e}>
      <erpl-section-label .text=${n}></erpl-section-label>
      ${i}
    </section>`}unread(e){if(e.schemaComplete)return d;let n=Math.max(e.unknownPartsTotal,e.unknownParts.length),i=n?`${n} ${n===1?"part":"parts"} not read`:"Some parts not read",s=n-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${i} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul class="mono">${e.unknownParts.map(o=>a`<li>${o}</li>`)}</ul>
            ${s>0?a`<p class="meta">… and ${s} more</p>`:d}`:d}
    </div>`}infoObject(e){let n=e.stockCoverage,i=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),s=(m,x)=>({label:m,value:x&&this.name(x),mono:!0}),o=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:s("Reference characteristic",e.exceptionRefIobj),l=ye([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},o,s("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},s("Inflow",e.inflowIobj),s("Outflow",e.outflowIobj),s("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:n?.periods},{label:"Stock coverage calculation",value:n?.calculationType},s("Stock key figure",n?.stockKeyfigure??null),s("Demand key figure",n?.demandKeyfigure??null),{label:"Time granularity",value:n?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((m,x)=>a`${x?", ":""}${this.name(m)}`):null,mono:!0},{label:"Master data",value:it(e.hasMasterData)},{label:"Texts",value:it(e.hasTexts,i)},{label:"Hierarchies",value:it(e.hasHierarchies,e.hierarchyTimeDependency)}]),c=e.attributes.map(m=>({id:m.name,cells:[a`<span class="mono">${this.name(m.name)}</span>`,[m.type&&(ni[m.type]??m.type),m.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${m.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${l}></erpl-kv-table>`)}
      ${c.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${c}
          ></erpl-divided-table>`):d}
    `}nodes(e){let n=[...e.nodes];for(let{node:i}of e.inputs)n.some(s=>s.name===i)||n.push({name:i,type:null,isDefault:!1,joins:[]});return n.map(i=>{let s=e.inputs.filter(o=>o.node===i.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(e.mappings.filter(l=>l.node===i.name&&l.input===o.input).length)]}));return this.block(`node-${i.name}`,`${i.type??"node"} ${i.name}`,a`
        ${i.joins.map(o=>a`<p class="join mono">Join: ${ur(o)}</p>`)}
        ${s.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${s}
            ></erpl-divided-table>`:d}
      `)})}mappings(e){if(!e.mappings.length)return d;let n=this.filter.trim().toLowerCase(),i=n?e.mappings.filter(c=>[c.target,At(c),c.input,c.node].some(m=>m.toLowerCase().includes(n))):e.mappings,s=new Set(e.mappings.map(c=>c.node)).size>1,o=i.slice(0,ri).map(c=>({id:`${c.node}/${c.input}/${c.target}`,cells:[a`<span class="mono">${this.name(c.target)}</span>`,a`<span class="mono">← ${At(c)}</span>`,a`<span class="mono muted">${c.input}</span>`,...s?[a`<span class="mono muted">${c.node}</span>`]:[]]})),l=i.length-o.length;return this.block("mappings","Mappings",a`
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
    `)}transformation(e){let n=ye([{label:"Source",value:Ae(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:Ae(this.name(e.targetName),e.targetType),mono:!0}]),i=e.rules.map((o,l)=>({id:`rule-${l}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${mr(o,c=>this.name(c))}</span>`]})),s=e.routines.map((o,l)=>({id:`routine-${l}`,cells:[a`<span class="mono">${hr(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`)}
      ${i.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${i}
          ></erpl-divided-table>`):d}
      ${s.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${s}></erpl-divided-table>`):d}
    `}other(e){if(e.infoObject||e.adso||e.hcpr||e.trfn||e.query||e.dtp||e.rsds)return d;let n=Object.keys(e.raw).filter(i=>i!=="schema_complete"&&!i.startsWith("unknown_parts"));return n.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${n.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):d}render(){let e=this.entity?.bw;if(!e)return d;let n=e.adso?ye([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[],i={block:(s,o,l)=>this.block(s,o,l),name:s=>this.name(s)};return a`
      ${this.unread(e)}
      ${e.query?br(e.query,i):d}
      ${e.dtp?gr(e.dtp,i):d}
      ${e.rsds?fr(e.rsds,i):d}
      ${e.infoObject?this.infoObject(e.infoObject):d}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`):d}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:d}
      ${e.trfn?this.transformation(e.trfn):d}
      ${this.other(e)}
    `}};Q.styles=[T,_`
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
    `],p([v({attribute:!1})],Q.prototype,"entity",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],Q.prototype,"transport",2),p([b()],Q.prototype,"references",2),p([b()],Q.prototype,"filter",2),p([b()],Q.prototype,"showUnread",2),Q=p([C("erpl-bw-section")],Q);var M=t=>typeof t=="object"&&t!==null&&!Array.isArray(t),R=t=>M(t)?t:null,$=t=>Array.isArray(t)?t.filter(M):[],g=t=>typeof t=="string"?t:null;function u(t){return typeof t=="string"?t===""?null:t:typeof t=="number"||typeof t=="boolean"?String(t):null}var K=t=>Array.isArray(t)?t.map(u).filter(r=>r!==null):[],S=t=>typeof t=="number"?Math.trunc(t):null,A=t=>typeof t=="boolean"?t:null;var ii=7;function $r(t,r){let e=be(t.extractedAt);return[t.domain,t.objectType,t.technicalName,e&&`extracted ${et(e,r)}`].filter(Boolean).join(" · ")}function _r(t,r){if(t.bw&&(!t.bw.schemaComplete||t.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(t.isCurated)return{kind:"success",label:"Curated"};let e=be(t.extractedAt),n=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate());return e&&(n(r)-n(e))/864e5>ii?{kind:"neutral",label:"Stale"}:null}var si=["Public","Internal","Confidential"];function oi(t){return si.find(e=>e.toLowerCase()===t?.toLowerCase())??t}var kr=t=>t.filter(r=>!!r.value);function Cr(t){return kr([{label:"Definition",value:t.bizDefinition},{label:"Owner",value:t.bizOwner},{label:"Line of business",value:t.bizLob},{label:"Confidentiality",value:oi(t.bizConfidentiality)},{label:"Curated by",value:t.bizCuratedBy},{label:"Curated at",value:Z(t.bizCuratedAt)}])}function Tr(t){if(!t.dataType)return"";let r=t.notes?.precision,e=t.length??(typeof r=="number"?r:null);return e===null?t.dataType:`${t.dataType}(${t.decimals?`${e},${t.decimals}`:e})`}function ai(t){return M(t)?[[t.low,t.high].filter(e=>e!==void 0&&e!=="").join(" – "),t.text].filter(Boolean).join(" "):String(t)}var li=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function ci(t){return t.annotations?t.annotations.map(String):Object.entries(t.notes??{}).filter(([r,e])=>!li.has(r)&&!(r==="info_object"&&e===t.name)).map(([r,e])=>`${r}: ${typeof e=="object"?JSON.stringify(e):e}`)}var wr=t=>t.length?a`${t.map(r=>a`<div>${r}</div>`)}`:null;function Sr(t){return kr([{label:"Check table",value:t.checkTable,mono:!0},{label:"Fixed values",value:wr((t.fixedValues??[]).map(ai))},{label:"Aggregation",value:t.aggregation},{label:"Unit",value:t.unit,mono:!0},{label:"Exception aggregation",value:t.exceptionAggregation},{label:"Non-cumulative",value:t.nonCumulative?"Yes":null},{label:"Formula",value:t.formula,mono:!0},{label:"Source expression",value:t.sourceExpression,mono:!0},{label:"Annotations",value:wr(ci(t)),mono:!0}])}var V=class extends w{constructor(){super(...arguments);this.entityId="";this.readOnly=!1;this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let n=this.renderRoot.querySelector(".more");n&&!e.composedPath().includes(n)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let n=await this.transport.getEntity(this.entityId);e===this.request&&(this.entity=n)}catch(n){e===this.request&&(this.failure=n instanceof Error?n.message:String(n))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,n){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,F(this,n)}}>${e}</button>`}link(e,n,i=""){return a`<a class=${i} href=${P(e)}
      @click=${s=>B(this,s,e)}>${n}</a>`}renderHeader(e,n){let i=_r(e,n);return a`<header>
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
      <div class="subtitle mono">${$r(e,n)}</div>
    </header>`}renderContext(e){let n=Cr(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${n.length?a`<erpl-kv-table .entries=${n}></erpl-kv-table>`:a`<p class="muted">Not curated yet${this.readOnly?d:a` · ${this.link({name:"curate",id:e.id},"Add business context")}`}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return d;let n=e.fields.map(i=>{let s=Sr(i);return{id:i.name,cells:[a`<span class="mono">${i.name}</span>${i.isKey?a` <span class="meta">key</span>`:d}`,i.role?.replace(/_/g," ")??"",a`<span class="mono">${Tr(i)}</span>`,i.description??""],detail:s.length?a`<erpl-kv-table .entries=${s}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${nt(e.id,a`<erpl-divided-table .header=${["Name","Role","Type","Description"]}
          .columns=${[3,2,2,4]} .rows=${n}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.entity;if(e===void 0)return a`<p class="note">Loading…</p>`;if(e===null)return a`<p class="note">This entity is not in the catalog.</p>`;let n=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(e,n)} ${this.renderContext(e)}
      ${e.bw?a`<erpl-bw-section .entity=${e} .transport=${this.transport}></erpl-bw-section>`:d}
      ${this.renderFields(e)}
    </div>`}};V.styles=[T,_`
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
    `],p([v({attribute:"entity-id"})],V.prototype,"entityId",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],V.prototype,"transport",2),p([v({attribute:"read-only",type:Boolean})],V.prototype,"readOnly",2),p([v({attribute:!1})],V.prototype,"now",2),p([b()],V.prototype,"entity",2),p([b()],V.prototype,"failure",2),p([b()],V.prototype,"menuOpen",2),V=p([C("erpl-entity-page")],V);var Ar="http://www.w3.org/2000/svg",Rr="http://www.w3.org/1999/xlink",di=new Set(["svg","g","defs","desc","title","rect","circle","ellipse","line","polyline","polygon","path","text","tspan","marker","linearGradient","radialGradient","stop","clipPath","pattern","mask"]);function pi(t){return!/url\s*\((?!\s*["']?\s*#)/i.test(t)}function ui(t){let r=t.localName.toLowerCase(),e=t.value;return t.name.toLowerCase().startsWith("on")||r.startsWith("on")||t.name==="xmlns"||t.name.startsWith("xmlns:")||t.name.startsWith("xml:")?!1:r==="href"||r.endsWith(":href")||r==="src"?e.trim().startsWith("#"):r==="style"&&(e.includes("\\")||e.includes("@"))?!1:pi(e)}function Or(t){let r=document.createElementNS(Ar,t.localName);for(let e of t.attributes)ui(e)&&(e.namespaceURI===Rr?r.setAttributeNS(Rr,e.name,e.value):e.name.includes(":")||r.setAttribute(e.name,e.value));for(let e of t.childNodes)e.nodeType===Node.TEXT_NODE?r.append(e.textContent??""):e.nodeType===Node.ELEMENT_NODE&&Er(e)&&r.append(Or(e));return r}var Er=t=>(t.namespaceURI===Ar||t.namespaceURI===null)&&di.has(t.localName);function Nr(t){let r=new DOMParser().parseFromString(t,"image/svg+xml"),e=r.documentElement;return!e||e.localName!=="svg"||!Er(e)||r.getElementsByTagName("parsererror").length?null:Or(e)}var mi="erpl-graph-state",Dr="(prefers-color-scheme: dark)";function hi(){let t=document.documentElement.dataset.theme;return t==="light"||t==="dark"?t:window.matchMedia?.(Dr).matches?"dark":"light"}var H=class extends w{constructor(){super(...arguments);this.entityId="";this.direction="both";this.depth=3;this.thumbnail=!1;this.unavailable="";this.request=0;this.onScheme=()=>void this.load()}connectedCallback(){super.connectedCallback(),this.scheme=window.matchMedia?.(Dr),this.scheme?.addEventListener("change",this.onScheme)}disconnectedCallback(){this.scheme?.removeEventListener("change",this.onScheme),super.disconnectedCallback()}willUpdate(e){["entityId","direction","depth","transport"].some(n=>e.has(n))&&(this.picture=void 0,this.unavailable="",this.load())}updated(){let e=this.unavailable?"none":this.picture?this.picture.diagram.edges.length?"ready":"empty":"loading";this.dataset.state!==e&&(this.dataset.state=e,this.dispatchEvent(new CustomEvent(mi,{detail:e})))}async load(){let e=++this.request,{transport:n,entityId:i,direction:s,depth:o}=this;if(!(!n||!i))try{let l=await n.lineageDiagram(i,{direction:s,maxDepth:o,variant:hi()});if(e!==this.request)return;let c=l.renderer!=="none"&&l.svg?Nr(l.svg):null;if(!c){this.picture=void 0,this.unavailable=l.reason??"the server sent no picture";return}this.unavailable="",this.picture={diagram:l,svg:this.prepare(c,l)}}catch(l){if(e!==this.request)return;this.picture=void 0,this.unavailable=l instanceof Error?l.message:String(l)}}prepare(e,n){let i=Number.parseFloat(e.getAttribute("width")??"")||0;e.removeAttribute("height"),e.setAttribute("width","100%"),i&&!this.thumbnail&&(e.style.minWidth=`${i}px`,e.style.maxWidth=`${i*1.25}px`),e.setAttribute("role","group"),e.setAttribute("aria-label",e.getAttribute("data-summary")??"Lineage diagram");let s=new Map(n.nodes.map(o=>[o.id,o]));for(let o of e.querySelectorAll("rect[data-node]")){let l=s.get(o.getAttribute("data-node"));if(!l||(l.id===this.entityId&&(o.classList.add("current"),o.setAttribute("aria-current","true")),this.thumbnail))continue;o.setAttribute("tabindex","0"),o.setAttribute("role","link");let c=l.displayName===l.technicalName?"":l.displayName;o.setAttribute("aria-label",[l.technicalName,l.objectType,c].filter(Boolean).join(", "))}return e}open(e){let i=e.target.closest("rect[data-node]")?.getAttribute("data-node");this.thumbnail||!i||!this.picture?.diagram.nodes.some(s=>s.id===i)||(e.preventDefault(),F(this,{name:"entity",id:i}))}onKey(e){(e.key==="Enter"||e.key===" ")&&this.open(e)}render(){if(this.unavailable)return this.thumbnail?d:a`<p class="meta note">No graph: ${this.unavailable}</p><slot name="fallback"></slot>`;let e=this.picture;if(!e)return this.transport&&this.entityId?a`<p class="meta">Loading…</p>`:d;let{diagram:n,svg:i}=e;if(this.thumbnail){let s={name:"relate",id:this.entityId,lens:"lineage",view:"graph"};return a`<a href=${P(s)} aria-label="Open the lineage graph"
        @click=${o=>B(this,o,s)}><div class="canvas">${i}</div></a>`}return a`<div class="canvas" @click=${this.open} @keydown=${this.onKey}>${i}</div>
      ${n.edges.length?d:a`<p class="meta note">No data flow is recorded for this entity.</p>`}
      ${n.truncated?a`<p class="meta note">Not everything is shown: the lineage goes on beyond this graph.</p>`:d}`}};H.styles=[T,_`
      .canvas { overflow: auto; }
      .canvas > svg { display: block; height: auto; margin: 0 auto; }
      rect[data-node] { cursor: pointer; }
      rect[data-node]:hover { stroke: var(--primary); stroke-width: 2px; }
      rect[data-node].current { fill: var(--primary-soft); stroke: var(--primary); stroke-width: 2.5px; }
      rect[data-node]:focus-visible { outline: none; stroke: var(--primary); stroke-width: 4px; }
      :host([thumbnail]) rect[data-node] { pointer-events: none; }
      a { display: block; }
      .note { margin-top: var(--space-xs); }
    `],p([v({attribute:"entity-id"})],H.prototype,"entityId",2),p([v()],H.prototype,"direction",2),p([v({type:Number})],H.prototype,"depth",2),p([v({type:Boolean,reflect:!0})],H.prototype,"thumbnail",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],H.prototype,"transport",2),p([b()],H.prototype,"picture",2),p([b()],H.prototype,"unavailable",2),H=p([C("erpl-lineage-graph")],H);var gi=new Set(["hcpr_input","lineage","field_mapping","xref","elem-provider"]);function Ot(t){return gi.has(t.kind)||t.kind==="uses"&&t.fromObjectType!=="FUGR/FF"}var Le=t=>Ot(t)?0:1;function ot(t,r,e){let n=t==="depends-on";return[...r.filter(i=>Ot(i)!==n).map(i=>({edge:i,side:"to"})),...e.filter(i=>Ot(i)===n).map(i=>({edge:i,side:"from"}))]}function Pr(t){return[{label:"System",value:g(t.system_sid)},{label:t.domain==="BW"?"InfoArea":"Package",value:g(t.package_or_infoarea)},{label:"Changed by",value:g(t.changed_by)},{label:"Changed at",value:Z(g(t.changed_at))},{label:"Extracted",value:Z(g(t.extracted_at))}].filter(r=>!!r.value)}async function Et(t){let r=await t(),e=[...r.edges];for(;r.nextCursor!==null;)r=await t(r.nextCursor),e.push(...r.edges);return e}var jr=(t,r)=>t.name<r.name?-1:t.name>r.name?1:t.what<r.what?-1:t.what>r.what?1:0;function Br(t,r,e){let n=r==="from"?t.fromId:t.toId,i=r==="from"?t.fromTechnicalName:t.toTechnicalName,s=r==="from"?t.fromDisplayName:t.toDisplayName;return{id:i===null?null:n,name:i??n,what:e,title:i===null?"Not in the catalog":s&&s!==i?s:void 0,unsure:i===null}}function Mr(t){return[...new Map(t.map(({edge:e,side:n})=>[`${n==="from"?e.fromId:e.toId} ${e.kind}`,{rank:Le(e),row:Br(e,n,tt(e.kind))}])).values()].sort((e,n)=>e.rank-n.rank||jr(e.row,n.row)).map(({row:e})=>e)}function Ir(t,r){let e=new Map;for(let n of t){let i=n.depth??1,s=e.get(n.toId);n.toId!==r&&(!s||i<(s.depth??1))&&e.set(n.toId,n)}return[...e.values()].map(n=>({edge:n,depth:n.depth??1})).map(({edge:n,depth:i})=>({depth:i,row:Br(n,"to",`${i} ${i===1?"hop":"hops"}`)})).sort((n,i)=>n.depth-i.depth||jr(n.row,i.row)).map(({row:n})=>n)}var Lr=500,Ur=3,fi=2,Fr=20,U=class extends w{constructor(){super(...arguments);this.entityId="";this.noLineage=!1;this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.pictured=!1;this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1,this.pictured=!1;let{transport:n,entityId:i}=this;if(!n||!i)return;let s=async(c,m)=>{try{let x=await m();e===this.request&&(this.loaded={...this.loaded,[c]:x})}catch(x){let f=x instanceof Error?x.message:String(x);e===this.request&&(this.failures={...this.failures,[c]:f})}};s("provenance",async()=>Pr(await n.callTool("catalog_get",{id:i})));let o=Promise.all([Et(c=>n.edgesFrom(i,{maxResults:Lr,cursor:c})),Et(c=>n.whereUsed(i,{maxResults:Lr,cursor:c}))]),l=async c=>Mr(ot(c,...await o));s("depends-on",()=>l("depends-on")),s("used-by",()=>l("used-by")),s("downstream",async()=>{let c=await n.lineage(i,{maxDepth:Ur});return e===this.request&&(this.truncated=c.truncated),Ir(c.chain,i)}),s("drivers",async()=>(await n.driverTree(i)).filter(c=>c.formula).map(c=>({id:null,name:c.name,what:c.formula,mono:!0})))}renderRow(e){let n=e.id===null?null:{name:"entity",id:e.id},i=n?a`<a class="name mono" href=${P(n)}
          @click=${s=>B(this,s,n)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"} ${e.unsure?"unsure":""}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line">${i}<span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:d}
    </li>`}renderList(e,n){if(!n.length)return a`<p class="muted">None</p>`;let i=this.expanded.has(e)||n.length<=Fr;return a`<ul>${(i?n:n.slice(0,Fr)).map(s=>this.renderRow(s))}</ul>
      ${i?d:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${n.length}</button>`}`}renderSection(e,n,i,s){let o=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${n}></erpl-section-label>
      ${o!==void 0?a`<p class="error" role="alert">Could not load: ${o}</p>`:i===void 0?a`<p class="muted">Loading…</p>`:s(i)}
    </section>`}renderRows(e,n){return this.renderSection(e,n,this.loaded[e],i=>this.renderList(e,i))}render(){if(!this.entityId||!this.transport)return d;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,n=>a`<erpl-kv-table .entries=${n}></erpl-kv-table>`)}
      ${this.noLineage?d:a`<section data-section="lineage" ?hidden=${!this.pictured}>
            ${this.pictured?a`<erpl-section-label text="Lineage"></erpl-section-label>`:d}
            <erpl-lineage-graph thumbnail entity-id=${this.entityId} direction="both" depth=${fi}
              .transport=${this.transport}
              @erpl-graph-state=${n=>this.pictured=n.detail==="ready"}
            ></erpl-lineage-graph>
          </section>`}
      ${this.renderRows("depends-on","Depends on")} ${this.renderRows("used-by","Used by")}
      ${this.renderSection("downstream","Downstream",this.loaded.downstream,n=>a`${this.renderList("downstream",n)}
          ${this.truncated?a`<p class="meta">The data flow continues beyond ${Ur} hops.</p>`:d}`)}
      ${e?this.renderRows("drivers","Drivers"):d}`}};U.styles=[T,_`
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
    `],p([v({attribute:"entity-id"})],U.prototype,"entityId",2),p([v({type:Boolean,attribute:"no-lineage"})],U.prototype,"noLineage",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],U.prototype,"transport",2),p([b()],U.prototype,"loaded",2),p([b()],U.prototype,"failures",2),p([b()],U.prototype,"expanded",2),p([b()],U.prototype,"truncated",2),p([b()],U.prototype,"pictured",2),U=p([C("erpl-entity-rail")],U);var vi=100,bi=50,yi=150,D=class extends w{constructor(){super(...arguments);this.selectedId="";this.domain="";this.query="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.error="";this.searches=0}willUpdate(e){e.has("transport")&&(this.types=void 0,this.listings=new Map,this.loadTree()),e.has("query")&&this.query&&(this.text=this.query.trim()),(e.has("transport")||e.has("domain")||e.has("query"))&&this.text&&this.runSearch()}disconnectedCallback(){super.disconnectedCallback(),clearTimeout(this.timer),this.timer=void 0}async attempt(e){this.error="";try{await e()}catch(n){this.error=n instanceof Error?n.message:String(n)}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[n,i]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=n,this.subtypes=i)})}loadRows(e,n){let i=this.transport;if(i)return this.attempt(async()=>{let s=this.listings.get(e),o=await i.search("",{...n,maxResults:vi,cursor:s?.nextCursor??void 0});i!==this.transport||this.listings.get(e)!==s||(this.listings=new Map(this.listings).set(e,{entities:[...s?.entities??[],...o.hits.map(l=>l.entity)],nextCursor:o.hasMore?o.nextCursor:null}))})}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let n=++this.searches,i=this.transport,s=this.text,o=e?this.hits:null;if(!s||!i){this.hits=null,this.error="";return}await this.attempt(async()=>{let l=await i.search(s,{domain:this.domain||void 0,maxResults:bi,cursor:o?.nextCursor??void 0});n===this.searches&&(this.hits={entities:[...o?.entities??[],...l.hits.map(c=>c.entity)],nextCursor:l.hasMore?l.nextCursor:null})})}onInput(){this.text=this.input.value.trim(),clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),yi)}toggle(e,n){let i=new Set(this.toggled);i.delete(e)||i.add(e),this.toggled=i,n&&i.has(e)&&!this.listings.has(e)&&n()}onKeyDown(e){let n=[...this.renderRoot.querySelectorAll("[data-item]")],i=e.composedPath()[0],s=n.indexOf(i),{key:o}=e;if(o==="ArrowDown")n[Math.min(s+1,n.length-1)]?.focus();else if(o==="ArrowUp"&&s>=0)(n[s-1]??this.input).focus();else if(o==="Enter"&&i===this.input)this.timer!==void 0?this.runSearch():this.hits?.entities[0]&&F(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&i.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&i.getAttribute("aria-expanded")==="true")i.click();else return;e.preventDefault()}renderRow(e,n){let i={name:"entity",id:e.id},s=e.displayName&&e.displayName!==e.technicalName;return a`<a
      class="item row level-${n}"
      data-item
      href=${P(i)}
      aria-current=${e.id===this.selectedId?"page":d}
      @click=${o=>B(this,o,i)}
    >
      <span class="mono">${e.technicalName}</span>
      ${s?a`<span class="meta" title=${e.displayName}>${e.displayName}</span>`:d}
    </a>`}renderMore(e,n){return a`<button class="item more level-${e}" data-item @click=${n}>Show more</button>`}renderNode(e,n,i,s,o,l){return a`<button
      class="item node level-${s}"
      data-item
      aria-expanded=${String(o)}
      @click=${()=>this.toggle(e,l)}
    >
      <span class="name">${n}</span><span class="meta">${i}</span>
    </button>`}renderListing(e,n,i,s){let o=this.listings.get(e);if(!o)return d;let l=s?o.entities.filter(s):o.entities;return a`${l.map(c=>this.renderRow(c,i))}
    ${o.nextCursor!==null?this.renderMore(i,()=>this.loadRows(e,n)):d}`}renderType({domain:e,objectType:n,count:i}){let s=`${e}/${n}`,o=this.toggled.has(s),l={domain:e,objectType:n},c=this.subtypes.filter(f=>f.domain===e&&f.objectType===n),m=i>c.reduce((f,h)=>f+h.count,0),x=m?()=>this.loadRows(s,l):void 0;return a`${this.renderNode(s,n,i,1,o,x)}
    ${o?a`${c.map(f=>{let h=`${s}/${f.objectSubtype}`,y={...l,objectSubtype:f.objectSubtype},k=this.toggled.has(h);return a`${this.renderNode(h,f.objectSubtype,f.count,2,k,()=>this.loadRows(h,y))}
          ${k?this.renderListing(h,y,3):d}`})}
        ${m?this.renderListing(s,l,2,f=>!f.objectSubtype):d}`:d}`}renderTree(){if(!this.types)return d;let e=this.types.filter(n=>!this.domain||n.domain===this.domain);return e.length?[...new Set(e.map(n=>n.domain))].map(n=>{let i=e.filter(l=>l.domain===n),s=!this.toggled.has(n),o=i.reduce((l,c)=>l+c.count,0);return a`${this.renderNode(n,n,o,0,s)}
      ${s?i.map(l=>this.renderType(l)):d}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderHits(e){return e.entities.length?a`${e.entities.map(n=>this.renderRow(n,0))}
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
      </nav>`}};D.styles=[T,_`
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
      .note { padding: var(--space-xs); color: var(--ink-subtle); }
      .error { padding: var(--space-xs); color: var(--danger); overflow-wrap: anywhere; }
    `],p([v({attribute:"selected-id"})],D.prototype,"selectedId",2),p([v()],D.prototype,"domain",2),p([v()],D.prototype,"query",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],D.prototype,"transport",2),p([b()],D.prototype,"types",2),p([b()],D.prototype,"subtypes",2),p([b()],D.prototype,"toggled",2),p([b()],D.prototype,"listings",2),p([b()],D.prototype,"text",2),p([b()],D.prototype,"hits",2),p([b()],D.prototype,"error",2),p([nr("input")],D.prototype,"input",2),D=p([C("erpl-catalog-explorer")],D);var ce=class extends w{constructor(){super(...arguments);this.selectedId="";this.domain=""}render(){return a`<erpl-catalog-explorer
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
      </div>`}};ce.styles=[T,_`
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
    `],p([v({attribute:"selected-id"})],ce.prototype,"selectedId",2),p([v()],ce.prototype,"domain",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],ce.prototype,"transport",2),ce=p([C("erpl-discover")],ce);var Vr=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],at=(t,r)=>t<r?-1:t>r?1:0;function Hr(t){let r=new Map;for(let e of t){let n=g(e.package_or_infoarea);if(!n)continue;let i=g(e.domain)??"",s=i==="BW",o=g(e.system_sid)??"",l=`${s?"infoarea":"package"} ${o} ${n}`,c=r.get(l)??{key:l,name:n,infoarea:s,sid:o,domains:[],count:0};c.domains.includes(i)||(c.domains=[...c.domains,i].sort(at)),c.count+=1,r.set(l,c)}return[...r.values()].sort((e,n)=>at(e.domains[0],n.domains[0])||at(e.name,n.name)||at(e.sid,n.sid))}function Jr(t){let r=t.next_cursor;return{hits:$(t.hits),next:t.has_more===!0&&typeof r=="number"?r:null}}var qr=t=>/^[\w./<>-]+$/.test(t)?t:`'${t.replaceAll("'","'\\''")}'`;function zr(t,r,e){let n=t.infoarea?"--infoarea":"--package";return`erpl-adt catalog build --sid ${qr(r||"<SID>")} ${n} ${qr(t.name)} --format ${e}`}var xi=500,J=class extends w{constructor(){super(...arguments);this.error="";this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let n=[],i;do{let s=Jr(await e.callTool("catalog_search",{query:"",max_results:xi,cursor:i}));n.push(...s.hits),i=s.next??void 0}while(i!==void 0&&e===this.transport);e===this.transport&&(this.scopes=Hr(n))}catch(n){e===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,n){let i=new Set(e.map(s=>s.sid)).size>1;return a`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${e.map(s=>a`<label class="scope">
            <input
              type="radio"
              name="scope"
              .value=${s.key}
              .checked=${s.key===n.key}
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
        ${Vr.map(e=>a`<label class="tile">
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
    </section>`}renderCommand(e){let n=e.sid||this.typedSid,i=zr(e,n,this.format),s=this.format==="openmetadata"&&!e.domains.some(o=>o==="DDIC"||o==="CDS");return a`<section>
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
        <button type="button" class="primary" ?disabled=${!n} @click=${()=>this.copy(i)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:d}
      ${s?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:d}
      <p class="note meta">
        Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let e=this.scopes,n=e?.find(i=>i.key===this.selected)??e?.[0];return a`
      <erpl-page-header title="Export" subtitle="Build a fresh feed from SAP with the command line"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${e&&n?[this.renderScopes(e,n),this.renderFormats(),this.renderCommand(n)]:d}
      ${e&&!n?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:d}
      ${this.transport&&!e&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};J.styles=[T,ne,_`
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
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([N({context:O,subscribe:!0}),v({attribute:!1})],J.prototype,"transport",2),p([b()],J.prototype,"scopes",2),p([b()],J.prototype,"error",2),p([b()],J.prototype,"selected",2),p([b()],J.prototype,"format",2),p([b()],J.prototype,"typedSid",2),p([b()],J.prototype,"copied",2),J=p([C("erpl-feed-export")],J);var Oe=(t,r,e=!1)=>r?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${t}</span>`:a`<span class=${e?"mono":""}>${t}</span>`;function Dt(t,r){return r==="from"?{id:t.fromId,name:t.fromTechnicalName,type:t.fromObjectType,label:t.fromDisplayName}:{id:t.toId,name:t.toTechnicalName,type:t.toObjectType,label:t.toDisplayName}}var Kr=(t,r)=>t.resolution!==""&&t.resolution!=="resolved"||Dt(t,r).name===null;function Wr(t,r,e,n,i){let s=Dt(t,r);return{id:t.id,cells:[Oe(s.name??s.id,e,s.name!==null),Oe(s.type??"",e),Oe(s.name===null?"Not in the catalog":s.label??"",e),Oe(n,e)],...s.name===null?{}:{onClick:()=>i(s.id)}}}function Gr(t,r){return{header:["Name","Type","Description","Relationship"],columns:[3,1,4,2],rows:[...t].sort((e,n)=>Le(e.edge)-Le(n.edge)).map(({edge:e,side:n})=>{let i=Kr(e,n),s=e.resolution!==""&&e.resolution!=="resolved"?` · ${e.resolution}`:"";return Wr(e,n,i,`${tt(e.kind)}${s}`,r)})}}function Nt(t,r,e,n){let i=l=>Dt(l,r).id,s=new Map,o=new Set;for(let l of t){let c=s.get(i(l));(!c||(l.depth??0)<(c.depth??0))&&s.set(i(l),l),Kr(l,r)||o.add(i(l))}return[...s.values()].sort((l,c)=>(l.depth??0)-(c.depth??0)).map(l=>({...Wr(l,r,!o.has(i(l)),e(l.depth??0),n),id:`${r} ${i(l)}`}))}var Qr=t=>({header:["Name","Type","Description","Hops"],columns:[3,1,4,2],rows:t});function Yr(t,r){return Qr(Nt(t,"to",String,r))}function Xr(t,r,e){return Qr([...Nt(t,"from",n=>`${n} up`,e),...Nt(r,"to",n=>`${n} down`,e)])}function Zr(t){return{header:["Field","Formula"],columns:[1,3],rows:t.map(r=>({id:r.name,cells:[Oe(r.name,!1,!0),Oe(r.formula,!1,!0)]}))}}var Pt={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},lineage:{label:"Lineage",empty:"No data flow is recorded for this entity"},drivers:{label:"Drivers",empty:"No calculated fields"}},jt=t=>t.out!==null||t.in!==null,wi={graph:"Graph",table:"Table"},en=t=>t instanceof Error?t.message:String(t),j=class extends w{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.view="";this.direction="both";this.depth=5;this.failure="";this.moreFailure="";this.loadingMore=!1;this.headerRequest=0;this.request=0}get current(){return se.includes(this.lens)?this.lens:"used-by"}get isFlow(){return this.current==="downstream"||this.current==="lineage"}get shownAs(){return this.view==="table"?"table":"graph"}willUpdate(e){let n=e.has("entityId")||e.has("transport");n&&this.loadEntity(),(n||["lens","direction","depth"].some(i=>e.has(i)))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let n=await this.transport.getEntity(this.entityId);e===this.headerRequest&&(this.entity=n)}catch{}}async fetch(e,n){let i=this.entityId;switch(n){case"used-by":case"depends-on":return{lens:n,...await this.page(e,n)};case"downstream":return{lens:n,lineage:await e.lineage(i,{maxDepth:this.depth})};case"lineage":{let s=c=>this.direction==="both"||this.direction===c?e.lineage(i,{maxDepth:this.depth,...c==="up"&&{direction:c}}):Promise.resolve(null),[o,l]=await Promise.all([s("up"),s("down")]);return{lens:n,up:o,down:l}}case"drivers":return{lens:n,fields:await e.driverTree(i)}}}async page(e,n,i){let s=this.entityId,o={edges:[],hasMore:!1,nextCursor:null},l=(x,f)=>f===null?Promise.resolve(o):x(f),c=i,m=[];do{let[x,f]=await Promise.all([l(h=>e.edgesFrom(s,h===void 0?{}:{cursor:h}),c?.out),l(h=>e.whereUsed(s,h===void 0?{}:{cursor:h}),c?.in)]);c={out:x.nextCursor,in:f.nextCursor},m=ot(n,x.edges,f.edges)}while(!m.length&&jt(c));return{neighbors:m,next:c}}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,!(!this.transport||!this.entityId))try{let n=await this.fetch(this.transport,this.current);e===this.request&&(this.data=n)}catch(n){e===this.request&&(this.failure=en(n))}}async loadMore(){let e=this.data;if(!this.transport||!e||!("neighbors"in e)||!jt(e.next)||this.loadingMore)return;let n=this.request;this.loadingMore=!0,this.moreFailure="";try{let i=await this.page(this.transport,e.lens,e.next);if(n!==this.request)return;this.data={lens:e.lens,neighbors:[...e.neighbors,...i.neighbors],next:i.next}}catch(i){n===this.request&&(this.moreFailure=en(i))}n===this.request&&(this.loadingMore=!1)}show(e,n=this.view){this.lens=e,this.view=n,F(this,{name:"relate",id:this.entityId,lens:e,...n&&{view:n}})}async onViewKey(e){e.key!=="ArrowRight"&&e.key!=="ArrowLeft"||(e.preventDefault(),e.stopPropagation(),this.show(this.current,this.shownAs==="graph"?"table":"graph"),await this.updateComplete,this.renderRoot.querySelector('.views [aria-selected="true"]')?.focus())}async onTabKey(e){let n=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!n)return;e.preventDefault();let i=se[(se.indexOf(this.current)+n+se.length)%se.length];this.show(i),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return d;let n={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${P(n)} @click=${i=>B(this,i,n)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){let n=i=>F(this,{name:"entity",id:i});switch(e.lens){case"used-by":case"depends-on":return Gr(e.neighbors,n);case"downstream":return Yr(e.lineage.chain,n);case"lineage":return Xr(e.up?.chain??[],e.down?.chain??[],n);case"drivers":return Zr(e.fields)}}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:d;let n=this.table(e);return a`
      ${nt(e.lens,a`<erpl-divided-table .header=${n.header} .columns=${n.columns} .rows=${n.rows}
          empty-text=${Pt[e.lens].empty}></erpl-divided-table>`)}
      ${e.lens==="downstream"&&e.lineage.truncated||e.lens==="lineage"&&(e.up?.truncated||e.down?.truncated)?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:d}
      ${"neighbors"in e&&jt(e.next)?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:d}
          </div>`:d}
    `}renderViews(){return this.isFlow?a`<div class="views" role="tablist" aria-label="View" @keydown=${this.onViewKey}>
      ${kt.map(e=>a`<button role="tab" aria-selected=${String(e===this.shownAs)}
          tabindex=${e===this.shownAs?"0":"-1"} @click=${()=>this.show(this.current,e)}>
          ${wi[e]}</button>`)}
    </div>`:d}renderPanel(){return!this.isFlow||this.shownAs==="table"?this.renderLens():a`<erpl-lineage-graph entity-id=${this.entityId} depth=${this.depth}
      direction=${this.current==="downstream"?"down":this.direction} .transport=${this.transport}>
      <div slot="fallback">${this.renderLens()}</div>
    </erpl-lineage-graph>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar">
        <div role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
          ${se.map(n=>a`<button role="tab" aria-selected=${String(n===e)}
              tabindex=${n===e?"0":"-1"} @click=${()=>this.show(n)}>${Pt[n].label}</button>`)}
        </div>
        ${this.renderViews()}
      </div>
      <div role="tabpanel" aria-label=${Pt[e].label}>${this.renderPanel()}</div>
    `}};j.styles=[T,_`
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
    `],p([v({attribute:"entity-id"})],j.prototype,"entityId",2),p([v()],j.prototype,"lens",2),p([v()],j.prototype,"view",2),p([v()],j.prototype,"direction",2),p([v({type:Number})],j.prototype,"depth",2),p([N({context:O,subscribe:!0}),v({attribute:!1})],j.prototype,"transport",2),p([b()],j.prototype,"entity",2),p([b()],j.prototype,"data",2),p([b()],j.prototype,"failure",2),p([b()],j.prototype,"moreFailure",2),p([b()],j.prototype,"loadingMore",2),j=p([C("erpl-relationships")],j);function $i(t){let r=be(t);return r?`${et(r,new Date)} ${Ie(t)}`:t}function tn(t,r){if(t==="ok"||t==="")return d;let e=t.charAt(0).toUpperCase()+t.slice(1);return a`<erpl-pill slot=${r??d} kind="warning">${e}</erpl-pill>`}var rn=t=>t.finishedAt||t.startedAt,de=class extends w{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[n,i]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:n,runs:i})}catch(n){e===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}renderStrip(e){let n=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${n.map(([i,s,o])=>a`<div class="stat">
          <div class="caps">${i.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${s}</div>
        </div>`)}
    </div>`}renderRuns(e){let n=e.map(i=>({id:i.id,cells:[a`<span class="mono">${Z(rn(i))}</span>`,i.scope,a`<span class="muted">${i.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${ir(i)}</span>${tn(i.status)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[3,3,2,4]}
        .rows=${n}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${$i(rn(e))} · ${e.scope}`:""}>
        ${e?tn(e.status,"pill"):d}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:d}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};de.styles=[T,ne,_`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([N({context:O,subscribe:!0}),v({attribute:!1})],de.prototype,"transport",2),p([b()],de.prototype,"data",2),p([b()],de.prototype,"error",2),de=p([C("erpl-sync-status")],de);var te=class extends w{constructor(){super();this.route={name:"discover"};this.addEventListener(Ct,e=>{e.stopPropagation(),this.router?.navigate(e.detail.route)})}connectedCallback(){super.connectedCallback(),this.router=new Xe,this.route=this.router.route,this.router.subscribe(e=>this.route=e)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <main class=${e?"flush":""}>${this.view(this.route)}</main>`}view(e){switch(e.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${e.name==="entity"?e.id:""}
          domain=${e.name==="discover"&&e.domain||d}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${e.id} lens=${e.lens??"used-by"}
          view=${e.view??""}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${e.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export></erpl-feed-export>`}}};te.styles=[T,_`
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
    `],p([$t({context:O}),v({attribute:!1})],te.prototype,"transport",2),p([b()],te.prototype,"route",2),te=p([C("erpl-app-shell")],te);var nn=t=>Object.entries(R(t)??{}).flatMap(([r,e])=>{let n=u(e);return n===null?[]:[[r,n]]});function _i(t){let r=u(t.low),e=u(t.high),n=[r,e].filter(Boolean).join(" – "),i=[u(t.op),n].filter(Boolean).join(" ");return{field:u(t.field)??u(t.name)??"",condition:i&&`${A(t.excluding)?"not ":""}${i}`,selected:A(t.selected)??!1,routine:u(t.routine)}}function sn(t){let r=R(t.dtp_settings);return r?{type:u(r.dtp_type),sourceName:u(r.source_name),sourceType:u(r.source_type),sourceSystem:u(r.source_system),targetName:u(r.target_name),targetType:u(r.target_type),updateMode:u(r.request_selection_mode),semanticGroup:K(r.semantic_groups),filterRoutine:u(r.filter_routine),settings:[r.extraction,r.execution,r.runtime,r.error_handling,r.dtp_execution,r.settings].flatMap(nn),flow:$(R(r.definition)?.program_flow).map(e=>u(e.name)??u(e.id)??"").filter(Boolean),filters:$(t.dtp_filters).sort((e,n)=>(S(e.ordinal)??0)-(S(n.ordinal)??0)).map(_i)}:null}var ki={true:"Yes",false:"No"},Ci={real_time:"Real-time delta",gen_delta_field:"Generic delta field",gen_delta_type:"Generic delta type",decimal_character:"Decimal character"},Ti=t=>t.replace(/^#\/\/\/[^/]*\//,"");function on(t){let r=R(t.rsds_settings);if(!r)return null;let e=R(r.adapter),n=R(r.delta),i=$(e?.generic_property).map(s=>`${u(s.attribute)}=${u(s.value)??""}`);return{sourceSystem:u(r.source_system),type:u(r.rsds_type),deltaProcess:u(r.delta_process),applicationComponent:u(r.application_component),adapter:e&&([u(e.name)??u(e.kind),...i].filter(Boolean).join(" · ")||null),delta:[n?.properties,n?.generic_delta,n?.conversion].flatMap(nn).filter(([s,o])=>!(s==="delta"&&o===r.delta_process)).map(([s,o])=>[Ci[s]??s,ki[o]??Ti(o)]),segments:$(r.segments).map(s=>({id:u(s.id)??"",description:u(s.description),psaVersion:u(R(s.technical_segment_info)?.psa_version),dateFrom:u(s.date_from_field),dateTo:u(s.date_to_field),language:u(s.language_field)})),fields:$(t.rsds_fields).map(s=>({name:u(s.name)??"",dataType:u(s.data_type),conversion:u(s.conversion_routine),transfer:A(s.transfer)}))}}var an=["rows","columns","free"],Si={Equal:"=",NotEqual:"<>",GreaterThan:">",GreaterEqual:">=",LessThan:"<",LessEqual:"<=",TopN:"top",BottomN:"bottom",TopPercent:"top %",BottomPercent:"bottom %"},Ue=t=>u(R(t.description)?.value);function Bt(t){return[...$(t.members),...$(t.child_members)].flatMap(r=>[r,...Bt(r)])}function Ri(t){let r=e=>{let n=u(R(t[`${e}_value`])?.value);if(n===null)return null;let i=u(t[`${e}_value_desc`]);return i&&i!==n?`${n} (${i})`:n};return[r("from"),r("to")].filter(Boolean).join(" – ")}function ln(t){let r=u(t.operator)??"Equal",e=Ri(t),n=r==="Between"?"":Si[r]??r;return`${A(t.exclude)?"not ":""}${[n,e].filter(Boolean).join(" ")}`}function Ai(t){return $(R(t.default_values)?.selections).flatMap(e=>$(e.tokens).map(ln))}function Oi(t,r){let e=u(R(t.first_member)?.member),n=S(t.alert_level);return[e&&r.get(e),ln(t),n===null?null:`(alert ${n})`].filter(Boolean).join(" ")}function Ei(t,r){return["condition","exception"].flatMap(e=>$(t[`${e}s`]).map((n,i)=>({name:Ue(n)??`${e==="condition"?"Condition":"Exception"} ${i+1}`,kind:e,active:A(n.active)??!0,rules:$(n.tokens).map(s=>Oi(s,r))})))}function cn(t){if(!Array.isArray(t.query_components))return null;let r=$(t.query_components).sort((h,y)=>(S(h.ordinal)??0)-(S(y.ordinal)??0)),e=R(r.find(h=>h.role==="component")?.definition)??{},n=R(e.main_component)??{},i=$(e.sub_components),s=h=>u(h.component_type)??"",o=new Map,l=new Map;for(let h of an)for(let y of $(n[h])){let k=u(y.info_object_name);k&&o.set(`${h}/${k}`,y);for(let E of Bt(y)){let z=u(E.id),re=Ue(E);z&&re&&l.set(z,re)}}let c=an.flatMap(h=>r.filter(y=>y.role===h).map(y=>{let k=u(y.name)??"",E=o.get(`${h}/${k}`),z=E?.kind==="CustomDimension",re=E&&z?Bt(E).map(Ue).filter(Boolean).join(", "):"",It=E?Ue(E):null;return{axis:h,name:k,structure:z,title:re?[It,re].filter(Boolean).join(": "):It}})),m=r.filter(h=>h.role==="filter"&&u(h.formula)!==null).map(h=>({name:u(h.name)??"",condition:u(h.formula),kind:R(h.attributes)?.usageType==="asFilter"?"Fixed":"Default"})),x=r.filter(h=>s(h)==="VARIABLE").map(h=>{let y=u(h.name)??"",k=i.find(E=>E.technical_name===y)??{};return{name:y,description:Ue(k),infoObject:u(k.info_object)??u(R(h.attributes)?.infoObject),type:u(k.type),represents:u(k.represents),inputType:u(k.input_type),processing:u(k.proc_type),defaults:Ai(k)}}),f=r.filter(h=>s(h)==="RESTRICTEDMEASURE"||s(h)==="CALCULATEDMEASURE"||(h.role==="member"||h.role==="definition")&&(s(h)==="selection"||s(h)==="formula")).map(h=>{let y=u(h.formula),k=s(h)==="RESTRICTEDMEASURE"||s(h)==="selection"&&(Array.isArray(h.restrictions)||!!y?.includes(" WHERE ")),E=u(h.exception_aggregation),z=u(h.exception_ref_iobj);return{name:u(h.name)??"",kind:k?"restricted":s(h)==="selection"?"basic":"calculated",definition:y,exception:E&&[E,z].filter(Boolean).join(" by ")}});return{infoProvider:u(e.info_provider),characteristics:c,filters:m,variables:x,keyFigures:f,conditions:Ei(n,l)}}function Ni(t){return{periods:S(t.periods),calculationType:u(t.calculation_type),stockKeyfigure:u(t.stock_keyfigure),demandKeyfigure:u(t.demand_keyfigure),timeGranularity:u(t.time_granularity)}}function Di(t){let r=R(t.infoobject);if(!r)return null;let e=R(r.stock_coverage),n=u(r.iobj_type),i=u(r.inventory_type);return{iobjType:n,aggregation:u(r.aggregation),exceptionAggregation:u(r.exception_aggregation),exceptionRefIobj:u(r.exception_ref_iobj),unitIobj:u(r.unit_iobj),fixedUnit:u(r.fixed_unit),fixedCurrency:u(r.fixed_currency),decimals:S(r.decimals),inventoryType:i,inflowIobj:u(r.inflow_iobj),outflowIobj:u(r.outflow_iobj),valueChangeIobj:u(r.value_change_iobj),stockCoverage:e&&Ni(e),hasMasterData:A(r.has_master_data),hasTexts:A(r.has_texts),textsLanguageDependent:A(r.texts_language_dependent),textsTimeDependent:A(r.texts_time_dependent),hasHierarchies:A(r.has_hierarchies),hierarchyTimeDependency:u(R(r.hierarchy_props)?.time_dependency),compounding:K($(t.iobj_compounding).map(s=>s.compound_iobj)),attributes:$(t.iobj_attributes).map(s=>({name:u(s.attribute_iobj)??"",type:u(s.attr_type),timeDependent:A(s.time_dependent),navName:u(s.nav_name)})),isKeyFigure:n==="KYF",isNonCumulative:i==="1"||i==="2"}}var dn={activate_data:["Activate data","activateData"],write_changelog:["Write change log","writeChangelog"],unique_records:["Unique data records","uniqueDataRecords"],direct_update:["Direct update","directUpdate"],planning_mode:["Planning mode","planningMode"],is_ncum:["Non-cumulative key figures","isNcum"],snapshot:["Snapshot scenario","snapShotScenario"],cube_delta_only:["Cube delta only","cubeDeltaOnly"]};function Pi(t){let r=R(t.adso_settings);if(!r)return null;let e=new Set(["ncumtim",...Object.values(dn).map(([,s])=>s)]),n=[];for(let[s,[o]]of Object.entries(dn)){let l=A(r[s]);l!==null&&n.push({label:o,value:l?"Yes":"No"})}let i=u(r.ncum_time);i!==null&&n.push({label:"Non-cumulative time characteristic",value:i});for(let[s,o]of Object.entries(R(r.settings)??{})){let l=u(o);!e.has(s)&&l!==null&&n.push({label:s,value:l})}return{modelType:u(r.model_type),rows:n}}function ji(t){let r={};for(let[e,n]of Object.entries(t)){let i=u(n);i!==null&&(r[e]=i)}return r.join_type===r.joinType&&delete r.join_type,{leftFields:K(t.left_fields),rightFields:K(t.right_fields),properties:r}}function Bi(t){return["hcpr_settings","hcpr_nodes","hcpr_inputs","hcpr_mappings"].some(e=>e in t)?{nodes:$(t.hcpr_nodes).map(e=>({name:u(e.node)??"",type:u(e.node_type),isDefault:A(e.is_default)??!1,joins:$(e.joins).map(ji)})),inputs:$(t.hcpr_inputs).map(e=>({node:u(e.node)??"",input:u(e.input)??"",alias:u(e.alias),provider:u(e.provider),providerType:u(e.provider_type)})),mappings:$(t.hcpr_mappings).map(e=>({node:u(e.node)??"",input:u(e.input)??"",target:u(e.target_field)??"",source:u(e.source_field),constant:typeof e.constant=="string"?e.constant:null,isNull:A(e.is_null)??!1}))}:null}function Mi(t){if(!["trfn_settings","trfn_rules","trfn_routines"].some(n=>n in t))return null;let e=R(t.trfn_settings);return{sourceName:u(e?.source_name),sourceType:u(e?.source_type),targetName:u(e?.target_name),targetType:u(e?.target_type),rules:$(t.trfn_rules).map(n=>({ruleId:u(n.rule_id),groupId:u(n.group_id),ruleType:u(n.rule_type),kind:u(n.kind),sourceFields:K(n.source_fields),targetFields:K(n.target_fields),formula:u(n.formula),constant:u(n.constant),lookupObject:u(n.lookup_object),lookupType:u(n.lookup_type),routineClass:u(n.routine_class),routineMethod:u(n.routine_method)})),routines:$(t.trfn_routines).map(n=>({kind:u(n.kind),className:u(n.class_name),method:u(n.method),field:u(n.field),source:u(n.abap_source)}))}}function pn(t){if(!M(t))return null;let r=K(t.unknown_parts);return{raw:t,infoObject:Di(t),adso:Pi(t),hcpr:Bi(t),trfn:Mi(t),query:cn(t),dtp:sn(t),rsds:on(t),schemaComplete:A(t.schema_complete)??!0,unknownParts:r,unknownPartsTotal:S(t.unknown_parts_total)??r.length}}function Ii(t){let r=R(t?.exception_aggregation),e=u(r?.type);if(!r||e===null)return null;let n=K(r.ref_characteristics),i=n.length?n.join(", "):u(r.ref_characteristic);return i===null?e:`${e} by ${i}`}function Li(t){let r=R(t.annotations);return{name:g(t.name)??"",dataType:g(t.data_type),role:g(t.role),description:g(t.description),length:S(t.length),decimals:S(t.decimals),aggregation:g(t.aggregation),unit:g(t.unit),formula:g(t.formula),isKey:A(t.is_key)??!1,checkTable:g(t.check_table),fixedValues:Array.isArray(t.fixed_values)?t.fixed_values:null,sourceExpression:g(t.source_expression),annotations:Array.isArray(t.annotations)?t.annotations:null,notes:r,exceptionAggregation:Ii(r),nonCumulative:r?.non_cumulative===!0}}function lt(t){let r=g(t.biz_curated_by),e=g(t.biz_curated_at);return{id:g(t.id)??"",domain:g(t.domain)??"",objectType:g(t.object_type)??"",objectSubtype:g(t.object_subtype),technicalName:g(t.technical_name)??"",displayName:g(t.display_name)??"",packageOrInfoarea:g(t.package_or_infoarea),bizDefinition:g(t.biz_definition),bizOwner:g(t.biz_owner),bizLob:g(t.biz_lob),bizConfidentiality:g(t.biz_confidentiality),bizCuratedBy:r,bizCuratedAt:e,extractedAt:g(t.extracted_at),changedAt:g(t.changed_at),sourceTable:g(t.source_table),fields:$(t.fields).map(Li),bw:pn(t.bw),isCurated:r!==null||e!==null}}function un(t){return{hits:$(t.hits).map(r=>({entity:lt(r),score:typeof r.score=="number"?r.score:0})),hasMore:A(t.has_more)??!1,nextCursor:S(t.next_cursor)}}function mn(t){return{id:g(t.id)??"",fromId:g(t.from_id)??"",toId:g(t.to_id)??"",kind:g(t.kind)??"",resolution:g(t.resolution)??"",detail:R(t.detail),depth:S(t.depth),fromTechnicalName:g(t.from_technical_name),fromObjectType:g(t.from_object_type),fromDisplayName:g(t.from_display_name),toTechnicalName:g(t.to_technical_name),toObjectType:g(t.to_object_type),toDisplayName:g(t.to_display_name)}}function Mt(t){return{edges:$(t.edges).map(mn),hasMore:A(t.has_more)??!1,nextCursor:S(t.next_cursor)}}function hn(t){return{chain:$(t.chain).map(mn),truncated:A(t.truncated)??!1,truncatedBy:g(t.truncated_by)}}function gn(t){return $(t.fields).map(r=>({name:g(r.name)??"",formula:g(r.formula)??""}))}function Ui(t){return{id:g(t.id)??"",startedAt:g(t.started_at)??"",finishedAt:g(t.finished_at)??"",mode:g(t.mode)??"",scope:g(t.scope)??"",added:S(t.added)??0,changed:S(t.changed)??0,removed:S(t.removed)??0,unchanged:S(t.unchanged)??0,status:g(t.status)??""}}function fn(t){return $(t.runs).map(Ui)}function vn(t){let r=R(t.cache_last_run);return{entityCount:S(t.entity_count)??0,fieldCount:S(t.field_count)??0,edgeCount:S(t.edge_count)??0,unresolvedEdgeCount:S(t.unresolved_edge_count)??0,curatedEntityCount:S(t.curated_entity_count)??0,schemaVersion:S(t.schema_version)??0,systemSid:g(t.system_sid),systemSids:Array.isArray(t.system_sids)?t.system_sids.map(String):[],cacheSyncedAt:g(t.cache_synced_at),cacheLastRun:r&&{finishedAt:g(r.finished_at)??"",scope:g(r.scope)??"",status:g(r.status)??""}}}function bn(t){return{domain:g(t.domain)??"",objectType:g(t.object_type)??"",count:S(t.count)??0}}function yn(t){return $(t.types).map(bn)}function xn(t){return $(t.subtypes).map(r=>({...bn(r),objectSubtype:g(r.object_subtype)??""}))}function wn(t){return{svg:g(t.svg),renderer:g(t.renderer)??"none",reason:g(t.reason),nodes:$(t.nodes).map(r=>({id:g(r.id)??"",technicalName:g(r.technical_name)??"",objectType:g(r.object_type)??"",displayName:g(r.display_name)??"",depth:S(r.depth)??0})),edges:$(t.edges).map(r=>({fromId:g(r.from_id)??"",toId:g(r.to_id)??"",kind:g(r.kind)??""})),truncated:A(t.truncated)??!1}}var I=class extends Error{constructor(e,n,i){super(n);this.kind=e;this.name="CatalogError";this.code=i}};function $n(t){let{code:r,message:e}=t??{};return new I("rpc",typeof e=="string"?e:"Unknown MCP error",typeof r=="number"?r:void 0)}function _n(t){if(t instanceof I)return t;let r=t instanceof Error?t.message:String(t);return new I("transport",r)}var Fi=t=>Object.fromEntries(Object.entries(t).filter(([,r])=>r!==void 0));function qi(t){let r=Array.isArray(t.content)?t.content[0]:void 0,e=M(r)&&typeof r.text=="string"?r.text:"The tool failed";try{let n=JSON.parse(e),i=M(n)&&M(n.error)?n.error:n;if(M(i)&&typeof i.message=="string")return new I("tool",i.message)}catch{}return new I("tool",e)}function Vi(t){if(!M(t))throw new I("protocol","Empty response from the MCP server");if(t.isError===!0)throw qi(t);if(M(t.structuredContent))return t.structuredContent;let r=Array.isArray(t.content)?t.content[0]:void 0;if(M(r)&&typeof r.text=="string"){try{let e=JSON.parse(r.text);if(M(e))return e}catch{}throw new I("protocol","The tool returned no JSON object")}throw new I("protocol","The tool returned no content")}var ct=class{async callTool(r,e={}){return Vi(await this.toolsCall(r,Fi(e)))}async search(r,e={}){return un(await this.callTool("catalog_search",{query:r,mode:e.mode,max_results:e.maxResults,cursor:e.cursor,domain:e.domain,object_type:e.objectType,subtype:e.objectSubtype,curated_only:e.curatedOnly}))}async getEntity(r){try{return lt(await this.callTool("catalog_get",{id:r}))}catch(e){if(e instanceof I&&e.message.startsWith("No entity with id"))return null;throw e}}async whereUsed(r,e={}){let n={id:r,max_results:e.maxResults,cursor:e.cursor};return Mt(await this.callTool("catalog_where_used",n))}async edgesFrom(r,e={}){return Mt(await this.callTool("catalog_edges",{id:r,kinds:e.kinds?.length?e.kinds:void 0,max_results:e.maxResults,cursor:e.cursor}))}async lineage(r,e={}){let n={id:r,max_depth:e.maxDepth,direction:e.direction};return hn(await this.callTool("catalog_lineage",n))}async lineageDiagram(r,e={}){let{direction:n,maxDepth:i,variant:s}=e,o={id:r,direction:n,max_depth:i,variant:s};return wn(await this.callTool("catalog_lineage_diagram",o))}async driverTree(r){return gn(await this.callTool("catalog_driver_tree",{id:r}))}async syncStatus(r={}){let e={max_results:r.maxResults};return fn(await this.callTool("catalog_sync_status",e))}async stats(){return vn(await this.callTool("catalog_stats"))}async objectTypes(r){let e={query:r||void 0};return yn(await this.callTool("catalog_object_types",e))}async objectSubtypes(r){let e={query:r||void 0};return xn(await this.callTool("catalog_object_subtypes",e))}async annotate(r,e){let{definition:n,owner:i,lob:s,confidentiality:o}=e;await this.callTool("catalog_annotate",{id:r,definition:n,owner:i,lob:s,confidentiality:o})}};var dt=class extends ct{constructor(e={}){super();this.nextId=1;this.url=`${(e.baseUrl??"").replace(/\/+$/,"")}/mcp`,this.fetch=e.fetch??((n,i)=>fetch(n,i)),this.timeoutMs=e.timeoutMs??3e4}async toolsCall(e,n){let i,s;try{i=await this.fetch(this.url,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify({jsonrpc:"2.0",id:this.nextId++,method:"tools/call",params:{name:e,arguments:n}}),signal:AbortSignal.timeout(this.timeoutMs)}),s=await i.text()}catch(l){throw _n(l)}let o;try{o=JSON.parse(s)}catch{}if(o?.error)throw $n(o.error);if(!i.ok)throw new I("transport",`The catalog server answered HTTP ${i.status}`);if(!o)throw new I("protocol","The catalog server did not answer with JSON");return o.result}};var kn=document.querySelector("erpl-app-shell");kn instanceof te&&(kn.transport=new dt);
