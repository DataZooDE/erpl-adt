var Vr=Object.defineProperty;var Fr=Object.getOwnPropertyDescriptor;var p=(i,r,e,t)=>{for(var s=t>1?void 0:t?Fr(r,e):r,n=i.length-1,o;n>=0;n--)(o=i[n])&&(s=(t?o(r,e,s):o(s))||s);return t&&s&&Vr(r,e,s),s};var Ae=globalThis,Te=Ae.ShadowRoot&&(Ae.ShadyCSS===void 0||Ae.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,Ge=Symbol(),$t=new WeakMap,ye=class{constructor(r,e,t){if(this._$cssResult$=!0,t!==Ge)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=r,this.t=e}get styleSheet(){let r=this.o,e=this.t;if(Te&&r===void 0){let t=e!==void 0&&e.length===1;t&&(r=$t.get(e)),r===void 0&&((this.o=r=new CSSStyleSheet).replaceSync(this.cssText),t&&$t.set(e,r))}return r}toString(){return this.cssText}},wt=i=>new ye(typeof i=="string"?i:i+"",void 0,Ge),y=(i,...r)=>{let e=i.length===1?i[0]:r.reduce((t,s,n)=>t+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(s)+i[n+1],i[0]);return new ye(e,i,Ge)},kt=(i,r)=>{if(Te)i.adoptedStyleSheets=r.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of r){let t=document.createElement("style"),s=Ae.litNonce;s!==void 0&&t.setAttribute("nonce",s),t.textContent=e.cssText,i.appendChild(t)}},Je=Te?i=>i:i=>i instanceof CSSStyleSheet?(r=>{let e="";for(let t of r.cssRules)e+=t.cssText;return wt(e)})(i):i;var{is:Hr,defineProperty:zr,getOwnPropertyDescriptor:Kr,getOwnPropertyNames:Wr,getOwnPropertySymbols:Gr,getPrototypeOf:Jr}=Object,_e=globalThis,Ct=_e.trustedTypes,Yr=Ct?Ct.emptyScript:"",Qr=_e.reactiveElementPolyfillSupport,xe=(i,r)=>i,$e={toAttribute(i,r){switch(r){case Boolean:i=i?Yr:null;break;case Object:case Array:i=i==null?i:JSON.stringify(i)}return i},fromAttribute(i,r){let e=i;switch(r){case Boolean:e=i!==null;break;case Number:e=i===null?null:Number(i);break;case Object:case Array:try{e=JSON.parse(i)}catch{e=null}}return e}},Ee=(i,r)=>!Hr(i,r),Rt={attribute:!0,type:String,converter:$e,reflect:!1,useDefault:!1,hasChanged:Ee};Symbol.metadata??=Symbol("metadata"),_e.litPropertyMetadata??=new WeakMap;var q=class extends HTMLElement{static addInitializer(r){this._$Ei(),(this.l??=[]).push(r)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(r,e=Rt){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(r)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(r,e),!e.noAccessor){let t=Symbol(),s=this.getPropertyDescriptor(r,t,e);s!==void 0&&zr(this.prototype,r,s)}}static getPropertyDescriptor(r,e,t){let{get:s,set:n}=Kr(this.prototype,r)??{get(){return this[e]},set(o){this[e]=o}};return{get:s,set(o){let d=s?.call(this);n?.call(this,o),this.requestUpdate(r,d,t)},configurable:!0,enumerable:!0}}static getPropertyOptions(r){return this.elementProperties.get(r)??Rt}static _$Ei(){if(this.hasOwnProperty(xe("elementProperties")))return;let r=Jr(this);r.finalize(),r.l!==void 0&&(this.l=[...r.l]),this.elementProperties=new Map(r.elementProperties)}static finalize(){if(this.hasOwnProperty(xe("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(xe("properties"))){let e=this.properties,t=[...Wr(e),...Gr(e)];for(let s of t)this.createProperty(s,e[s])}let r=this[Symbol.metadata];if(r!==null){let e=litPropertyMetadata.get(r);if(e!==void 0)for(let[t,s]of e)this.elementProperties.set(t,s)}this._$Eh=new Map;for(let[e,t]of this.elementProperties){let s=this._$Eu(e,t);s!==void 0&&this._$Eh.set(s,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(r){let e=[];if(Array.isArray(r)){let t=new Set(r.flat(1/0).reverse());for(let s of t)e.unshift(Je(s))}else r!==void 0&&e.push(Je(r));return e}static _$Eu(r,e){let t=e.attribute;return t===!1?void 0:typeof t=="string"?t:typeof r=="string"?r.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(r=>this.enableUpdating=r),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(r=>r(this))}addController(r){(this._$EO??=new Set).add(r),this.renderRoot!==void 0&&this.isConnected&&r.hostConnected?.()}removeController(r){this._$EO?.delete(r)}_$E_(){let r=new Map,e=this.constructor.elementProperties;for(let t of e.keys())this.hasOwnProperty(t)&&(r.set(t,this[t]),delete this[t]);r.size>0&&(this._$Ep=r)}createRenderRoot(){let r=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return kt(r,this.constructor.elementStyles),r}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(r=>r.hostConnected?.())}enableUpdating(r){}disconnectedCallback(){this._$EO?.forEach(r=>r.hostDisconnected?.())}attributeChangedCallback(r,e,t){this._$AK(r,t)}_$ET(r,e){let t=this.constructor.elementProperties.get(r),s=this.constructor._$Eu(r,t);if(s!==void 0&&t.reflect===!0){let n=(t.converter?.toAttribute!==void 0?t.converter:$e).toAttribute(e,t.type);this._$Em=r,n==null?this.removeAttribute(s):this.setAttribute(s,n),this._$Em=null}}_$AK(r,e){let t=this.constructor,s=t._$Eh.get(r);if(s!==void 0&&this._$Em!==s){let n=t.getPropertyOptions(s),o=typeof n.converter=="function"?{fromAttribute:n.converter}:n.converter?.fromAttribute!==void 0?n.converter:$e;this._$Em=s;let d=o.fromAttribute(e,n.type);this[s]=d??this._$Ej?.get(s)??d,this._$Em=null}}requestUpdate(r,e,t,s=!1,n){if(r!==void 0){let o=this.constructor;if(s===!1&&(n=this[r]),t??=o.getPropertyOptions(r),!((t.hasChanged??Ee)(n,e)||t.useDefault&&t.reflect&&n===this._$Ej?.get(r)&&!this.hasAttribute(o._$Eu(r,t))))return;this.C(r,e,t)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(r,e,{useDefault:t,reflect:s,wrapped:n},o){t&&!(this._$Ej??=new Map).has(r)&&(this._$Ej.set(r,o??e??this[r]),n!==!0||o!==void 0)||(this._$AL.has(r)||(this.hasUpdated||t||(e=void 0),this._$AL.set(r,e)),s===!0&&this._$Em!==r&&(this._$Eq??=new Set).add(r))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let r=this.scheduleUpdate();return r!=null&&await r,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[s,n]of this._$Ep)this[s]=n;this._$Ep=void 0}let t=this.constructor.elementProperties;if(t.size>0)for(let[s,n]of t){let{wrapped:o}=n,d=this[s];o!==!0||this._$AL.has(s)||d===void 0||this.C(s,void 0,n,d)}}let r=!1,e=this._$AL;try{r=this.shouldUpdate(e),r?(this.willUpdate(e),this._$EO?.forEach(t=>t.hostUpdate?.()),this.update(e)):this._$EM()}catch(t){throw r=!1,this._$EM(),t}r&&this._$AE(e)}willUpdate(r){}_$AE(r){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(r)),this.updated(r)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(r){return!0}update(r){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(r){}firstUpdated(r){}};q.elementStyles=[],q.shadowRootOptions={mode:"open"},q[xe("elementProperties")]=new Map,q[xe("finalized")]=new Map,Qr?.({ReactiveElement:q}),(_e.reactiveElementVersions??=[]).push("2.1.2");var Qe=globalThis,St=i=>i,Pe=Qe.trustedTypes,At=Pe?Pe.createPolicy("lit-html",{createHTML:i=>i}):void 0,Xe="$lit$",V=`lit$${Math.random().toFixed(9).slice(2)}$`,Ze="?"+V,Xr=`<${Ze}>`,te=document,ke=()=>te.createComment(""),Ce=i=>i===null||typeof i!="object"&&typeof i!="function",et=Array.isArray,Dt=i=>et(i)||typeof i?.[Symbol.iterator]=="function",Ye=`[ 	
\f\r]`,we=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,Tt=/-->/g,_t=/>/g,Z=RegExp(`>|${Ye}(?:([^\\s"'>=/]+)(${Ye}*=${Ye}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),Et=/'/g,Pt=/"/g,Lt=/^(?:script|style|textarea|title)$/i,tt=i=>(r,...e)=>({_$litType$:i,strings:r,values:e}),a=tt(1),rt=tt(2),Fi=tt(3),E=Symbol.for("lit-noChange"),c=Symbol.for("lit-nothing"),Nt=new WeakMap,ee=te.createTreeWalker(te,129);function Ot(i,r){if(!et(i)||!i.hasOwnProperty("raw"))throw Error("invalid template strings array");return At!==void 0?At.createHTML(r):r}var Mt=(i,r)=>{let e=i.length-1,t=[],s,n=r===2?"<svg>":r===3?"<math>":"",o=we;for(let d=0;d<e;d++){let l=i[d],u,v,m=-1,b=0;for(;b<l.length&&(o.lastIndex=b,v=o.exec(l),v!==null);)b=o.lastIndex,o===we?v[1]==="!--"?o=Tt:v[1]!==void 0?o=_t:v[2]!==void 0?(Lt.test(v[2])&&(s=RegExp("</"+v[2],"g")),o=Z):v[3]!==void 0&&(o=Z):o===Z?v[0]===">"?(o=s??we,m=-1):v[1]===void 0?m=-2:(m=o.lastIndex-v[2].length,u=v[1],o=v[3]===void 0?Z:v[3]==='"'?Pt:Et):o===Pt||o===Et?o=Z:o===Tt||o===_t?o=we:(o=Z,s=void 0);let w=o===Z&&i[d+1].startsWith("/>")?" ":"";n+=o===we?l+Xr:m>=0?(t.push(u),l.slice(0,m)+Xe+l.slice(m)+V+w):l+V+(m===-2?d:w)}return[Ot(i,n+(i[e]||"<?>")+(r===2?"</svg>":r===3?"</math>":"")),t]},Re=class i{constructor({strings:r,_$litType$:e},t){let s;this.parts=[];let n=0,o=0,d=r.length-1,l=this.parts,[u,v]=Mt(r,e);if(this.el=i.createElement(u,t),ee.currentNode=this.el.content,e===2||e===3){let m=this.el.content.firstChild;m.replaceWith(...m.childNodes)}for(;(s=ee.nextNode())!==null&&l.length<d;){if(s.nodeType===1){if(s.hasAttributes())for(let m of s.getAttributeNames())if(m.endsWith(Xe)){let b=v[o++],w=s.getAttribute(m).split(V),R=/([.?@])?(.*)/.exec(b);l.push({type:1,index:n,name:R[2],strings:w,ctor:R[1]==="."?De:R[1]==="?"?Le:R[1]==="@"?Oe:ie}),s.removeAttribute(m)}else m.startsWith(V)&&(l.push({type:6,index:n}),s.removeAttribute(m));if(Lt.test(s.tagName)){let m=s.textContent.split(V),b=m.length-1;if(b>0){s.textContent=Pe?Pe.emptyScript:"";for(let w=0;w<b;w++)s.append(m[w],ke()),ee.nextNode(),l.push({type:2,index:++n});s.append(m[b],ke())}}}else if(s.nodeType===8)if(s.data===Ze)l.push({type:2,index:n});else{let m=-1;for(;(m=s.data.indexOf(V,m+1))!==-1;)l.push({type:7,index:n}),m+=V.length-1}n++}}static createElement(r,e){let t=te.createElement("template");return t.innerHTML=r,t}};function re(i,r,e=i,t){if(r===E)return r;let s=t!==void 0?e._$Co?.[t]:e._$Cl,n=Ce(r)?void 0:r._$litDirective$;return s?.constructor!==n&&(s?._$AO?.(!1),n===void 0?s=void 0:(s=new n(i),s._$AT(i,e,t)),t!==void 0?(e._$Co??=[])[t]=s:e._$Cl=s),s!==void 0&&(r=re(i,s._$AS(i,r.values),s,t)),r}var Ne=class{constructor(r,e){this._$AV=[],this._$AN=void 0,this._$AD=r,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(r){let{el:{content:e},parts:t}=this._$AD,s=(r?.creationScope??te).importNode(e,!0);ee.currentNode=s;let n=ee.nextNode(),o=0,d=0,l=t[0];for(;l!==void 0;){if(o===l.index){let u;l.type===2?u=new de(n,n.nextSibling,this,r):l.type===1?u=new l.ctor(n,l.name,l.strings,this,r):l.type===6&&(u=new Me(n,this,r)),this._$AV.push(u),l=t[++d]}o!==l?.index&&(n=ee.nextNode(),o++)}return ee.currentNode=te,s}p(r){let e=0;for(let t of this._$AV)t!==void 0&&(t.strings!==void 0?(t._$AI(r,t,e),e+=t.strings.length-2):t._$AI(r[e])),e++}},de=class i{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(r,e,t,s){this.type=2,this._$AH=c,this._$AN=void 0,this._$AA=r,this._$AB=e,this._$AM=t,this.options=s,this._$Cv=s?.isConnected??!0}get parentNode(){let r=this._$AA.parentNode,e=this._$AM;return e!==void 0&&r?.nodeType===11&&(r=e.parentNode),r}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(r,e=this){r=re(this,r,e),Ce(r)?r===c||r==null||r===""?(this._$AH!==c&&this._$AR(),this._$AH=c):r!==this._$AH&&r!==E&&this._(r):r._$litType$!==void 0?this.$(r):r.nodeType!==void 0?this.T(r):Dt(r)?this.k(r):this._(r)}O(r){return this._$AA.parentNode.insertBefore(r,this._$AB)}T(r){this._$AH!==r&&(this._$AR(),this._$AH=this.O(r))}_(r){this._$AH!==c&&Ce(this._$AH)?this._$AA.nextSibling.data=r:this.T(te.createTextNode(r)),this._$AH=r}$(r){let{values:e,_$litType$:t}=r,s=typeof t=="number"?this._$AC(r):(t.el===void 0&&(t.el=Re.createElement(Ot(t.h,t.h[0]),this.options)),t);if(this._$AH?._$AD===s)this._$AH.p(e);else{let n=new Ne(s,this),o=n.u(this.options);n.p(e),this.T(o),this._$AH=n}}_$AC(r){let e=Nt.get(r.strings);return e===void 0&&Nt.set(r.strings,e=new Re(r)),e}k(r){et(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,t,s=0;for(let n of r)s===e.length?e.push(t=new i(this.O(ke()),this.O(ke()),this,this.options)):t=e[s],t._$AI(n),s++;s<e.length&&(this._$AR(t&&t._$AB.nextSibling,s),e.length=s)}_$AR(r=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);r!==this._$AB;){let t=St(r).nextSibling;St(r).remove(),r=t}}setConnected(r){this._$AM===void 0&&(this._$Cv=r,this._$AP?.(r))}},ie=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(r,e,t,s,n){this.type=1,this._$AH=c,this._$AN=void 0,this.element=r,this.name=e,this._$AM=s,this.options=n,t.length>2||t[0]!==""||t[1]!==""?(this._$AH=Array(t.length-1).fill(new String),this.strings=t):this._$AH=c}_$AI(r,e=this,t,s){let n=this.strings,o=!1;if(n===void 0)r=re(this,r,e,0),o=!Ce(r)||r!==this._$AH&&r!==E,o&&(this._$AH=r);else{let d=r,l,u;for(r=n[0],l=0;l<n.length-1;l++)u=re(this,d[t+l],e,l),u===E&&(u=this._$AH[l]),o||=!Ce(u)||u!==this._$AH[l],u===c?r=c:r!==c&&(r+=(u??"")+n[l+1]),this._$AH[l]=u}o&&!s&&this.j(r)}j(r){r===c?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,r??"")}},De=class extends ie{constructor(){super(...arguments),this.type=3}j(r){this.element[this.name]=r===c?void 0:r}},Le=class extends ie{constructor(){super(...arguments),this.type=4}j(r){this.element.toggleAttribute(this.name,!!r&&r!==c)}},Oe=class extends ie{constructor(r,e,t,s,n){super(r,e,t,s,n),this.type=5}_$AI(r,e=this){if((r=re(this,r,e,0)??c)===E)return;let t=this._$AH,s=r===c&&t!==c||r.capture!==t.capture||r.once!==t.once||r.passive!==t.passive,n=r!==c&&(t===c||s);s&&this.element.removeEventListener(this.name,this,t),n&&this.element.addEventListener(this.name,this,r),this._$AH=r}handleEvent(r){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,r):this._$AH.handleEvent(r)}},Me=class{constructor(r,e,t){this.element=r,this.type=6,this._$AN=void 0,this._$AM=e,this.options=t}get _$AU(){return this._$AM._$AU}_$AI(r){re(this,r)}},It={M:Xe,P:V,A:Ze,C:1,L:Mt,R:Ne,D:Dt,V:re,I:de,H:ie,N:Le,U:Oe,B:De,F:Me},Zr=Qe.litHtmlPolyfillSupport;Zr?.(Re,de),(Qe.litHtmlVersions??=[]).push("3.3.3");var jt=(i,r,e)=>{let t=e?.renderBefore??r,s=t._$litPart$;if(s===void 0){let n=e?.renderBefore??null;t._$litPart$=s=new de(r.insertBefore(ke(),n),n,void 0,e??{})}return s._$AI(i),s};var it=globalThis,g=class extends q{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let r=super.createRenderRoot();return this.renderOptions.renderBefore??=r.firstChild,r}update(r){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(r),this._$Do=jt(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return E}};g._$litElement$=!0,g.finalized=!0,it.litElementHydrateSupport?.({LitElement:g});var ei=it.litElementPolyfillSupport;ei?.({LitElement:g});(it.litElementVersions??=[]).push("4.2.2");var x=i=>(r,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(i,r)}):customElements.define(i,r)};var ti={attribute:!0,type:String,converter:$e,reflect:!1,hasChanged:Ee},ri=(i=ti,r,e)=>{let{kind:t,metadata:s}=e,n=globalThis.litPropertyMetadata.get(s);if(n===void 0&&globalThis.litPropertyMetadata.set(s,n=new Map),t==="setter"&&((i=Object.create(i)).wrapped=!0),n.set(e.name,i),t==="accessor"){let{name:o}=e;return{set(d){let l=r.get.call(this);r.set.call(this,d),this.requestUpdate(o,l,i,!0,d)},init(d){return d!==void 0&&this.C(o,void 0,i,d),d}}}if(t==="setter"){let{name:o}=e;return function(d){let l=this[o];r.call(this,d),this.requestUpdate(o,l,i,!0,d)}}throw Error("Unsupported decorator location: "+t)};function h(i){return(r,e)=>typeof e=="object"?ri(i,r,e):((t,s,n)=>{let o=s.hasOwnProperty(n);return s.constructor.createProperty(n,t),o?Object.getOwnPropertyDescriptor(s,n):void 0})(i,r,e)}function f(i){return h({...i,state:!0,attribute:!1})}var se=(i,r,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof r!="object"&&Object.defineProperty(i,r,e),e);function Ut(i,r){return(e,t,s)=>{let n=o=>o.renderRoot?.querySelector(i)??null;if(r){let{get:o,set:d}=typeof t=="object"?e:s??(()=>{let l=Symbol();return{get(){return this[l]},set(u){this[l]=u}}})();return se(e,t,{get(){let l=o.call(this);return l===void 0&&(l=n(this),(l!==null||this.hasUpdated)&&d.call(this,l)),l}})}return se(e,t,{get(){return n(this)}})}}var $=y`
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
`,z=y`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var ne=class extends g{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};ne.styles=[$,z,y`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],p([h()],ne.prototype,"text",2),p([h({type:Boolean,reflect:!0,attribute:"on-sidebar"})],ne.prototype,"onSidebar",2),ne=p([x("erpl-section-label")],ne);var K=class extends Event{constructor(r,e,t,s){super("context-request",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e,this.callback=t,this.subscribe=s??!1}};var ce=class{constructor(r,e,t,s){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(n,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=n,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(n,o)),this.unsubscribe=o},this.host=r,e.context!==void 0){let n=e;this.context=n.context,this.callback=n.callback,this.subscribe=n.subscribe??!1}else this.context=e,this.callback=t,this.subscribe=s??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new K(this.context,this.host,this.t,this.subscribe))}};var Ie=class{get value(){return this.o}set value(r){this.setValue(r)}setValue(r,e=!1){let t=e||!Object.is(r,this.o);this.o=r,t&&this.updateObservers()}constructor(r){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:t}]of this.subscriptions)e(this.o,t)},r!==void 0&&(this.value=r)}addCallback(r,e,t){if(!t)return void r(this.value);this.subscriptions.has(r)||this.subscriptions.set(r,{disposer:()=>{this.subscriptions.delete(r)},consumerHost:e});let{disposer:s}=this.subscriptions.get(r);r(this.value,s)}clearCallbacks(){this.subscriptions.clear()}};var st=class extends Event{constructor(r,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e}},pe=class extends Ie{constructor(r,e,t){super(e.context!==void 0?e.initialValue:t),this.onContextRequest=s=>{if(s.context!==this.context)return;let n=s.contextTarget??s.composedPath()[0];n!==this.host&&(s.stopPropagation(),this.addCallback(s.callback,n,s.subscribe))},this.onProviderRequest=s=>{if(s.context!==this.context||(s.contextTarget??s.composedPath()[0])===this.host)return;let n=new Set;for(let[o,{consumerHost:d}]of this.subscriptions)n.has(o)||(n.add(o),d.dispatchEvent(new K(this.context,d,o,!0)));s.stopPropagation()},this.host=r,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new st(this.context,this.host))}};function nt({context:i}){return(r,e)=>{let t=new WeakMap;if(typeof e=="object")return{get(){return r.get.call(this)},set(s){return t.get(this).setValue(s),r.set.call(this,s)},init(s){return t.set(this,new pe(this,{context:i,initialValue:s})),s}};{r.constructor.addInitializer((o=>{t.set(o,new pe(o,{context:i}))}));let s=Object.getOwnPropertyDescriptor(r,e),n;if(s===void 0){let o=new WeakMap;n={get(){return o.get(this)},set(d){t.get(this).setValue(d),o.set(this,d)},configurable:!0,enumerable:!0}}else{let o=s.set;n={...s,set(d){t.get(this).setValue(d),o?.call(this,d)}}}return void Object.defineProperty(r,e,n)}}}function C({context:i,subscribe:r}){return(e,t)=>{typeof t=="object"?t.addInitializer((function(){new ce(this,{context:i,callback:s=>{e.set.call(this,s)},subscribe:r})})):e.constructor.addInitializer((s=>{new ce(s,{context:i,callback:n=>{s[t]=n},subscribe:r})}))}}var W=["used-by","depends-on","downstream","lineage","drivers"],at=["graph","table"],ot={name:"discover"};function si(i){let[r="",e=""]=i.split("?",2),t=new URLSearchParams(e),s;try{s=r.split("/").filter(Boolean).map(decodeURIComponent)}catch{return ot}let[n,o,d]=s;if(s.length===0){let l=t.get("domain");return l?{name:"discover",domain:l}:ot}if(n==="admin"&&s.length===2&&(o==="sync"||o==="feed"))return{name:o};if(n==="curate"&&o&&s.length===2)return{name:"curate",id:o};if(n==="entity"&&o&&s.length===2)return{name:"entity",id:o};if(n==="entity"&&o&&s.length===3&&d==="relate"){let l=W.find(v=>v===t.get("lens")),u=at.find(v=>v===t.get("view"));return{name:"relate",id:o,...l&&{lens:l},...u&&{view:u}}}return ot}function A(i){switch(i.name){case"discover":return i.domain?`/?${new URLSearchParams({domain:i.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(i.id)}`;case"relate":{let r=new URLSearchParams({...i.lens&&{lens:i.lens},...i.view&&{view:i.view}}).toString();return`/entity/${encodeURIComponent(i.id)}/relate${r&&`?${r}`}`}case"curate":return`/curate/${encodeURIComponent(i.id)}`;case"sync":return"/admin/sync";case"feed":return"/admin/feed"}}var je=class{constructor(r=window){this.win=r;this.listeners=new Set;this.onPopState=()=>this.show(this.address());this.current=this.address(),r.addEventListener("popstate",this.onPopState)}get route(){return this.current}navigate(r,{replace:e=!1}={}){this.win.history[e?"replaceState":"pushState"](null,"",A(r)),this.show(r)}subscribe(r){return this.listeners.add(r),()=>this.listeners.delete(r)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return si(this.win.location.pathname+this.win.location.search)}show(r){this.current=r;for(let e of this.listeners)e(r)}};var lt="erpl-navigate";function N(i,r){i.dispatchEvent(new CustomEvent(lt,{detail:{route:r},bubbles:!0,composed:!0}))}function _(i,r,e){r.button!==0||r.metaKey||r.ctrlKey||r.shiftKey||r.altKey||(r.preventDefault(),N(i,e))}var k=Symbol.for("erpl-adt-transport");var ni=["ABAP","DDIC","CDS","BW"],oi=i=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${rt`<path d=${i} />`}</svg>`,dt={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},I=class extends g{constructor(){super(...arguments);this.route={name:"discover"};this.failure=""}updated(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.stats=void 0,this.types=void 0,this.failure="",!!e)try{let[t,s]=await Promise.all([e.stats(),e.objectTypes()]);if(e!==this.transport)return;this.stats=t,this.types=s}catch(t){if(e!==this.transport)return;this.failure=t instanceof Error?t.message:String(t)}}render(){let{route:e,stats:t}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${rt`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:dt.discover,current:e.name==="entity"||e.name==="discover"&&!e.domain,count:t?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:dt.sync,current:e.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:dt.feed,current:e.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${ni.map(s=>{let n=this.count(s);return this.link({name:"discover",domain:s},s,{current:e.name==="discover"&&e.domain===s,count:n,empty:n===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(t=>t.domain===e).reduce((t,s)=>t+s.count,0)}link(e,t,s){return a`<a
      href=${A(e)}
      class=${s.empty?"empty":""}
      aria-current=${s.current?"page":c}
      @click=${n=>_(this,n,e)}
    >
      ${s.icon?oi(s.icon):c}
      <span class="label">${t}</span>
      ${s.count===void 0?c:a`<span class="count">${s.count}</span>`}
      ${s.extra??c}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return c;let t=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${t} title=${t}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return c;let{schemaVersion:e,cacheSyncedAt:t}=this.stats,s=[e?`schema v${e}`:"",t?`synced ${t.slice(11,16)}`:""].filter(Boolean);return s.length===0?c:a`<footer title=${t??c}>${s.join(" · ")}</footer>`}};I.styles=[$,y`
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
    `],p([C({context:k,subscribe:!0}),h({attribute:!1})],I.prototype,"transport",2),p([h({attribute:!1})],I.prototype,"route",2),p([f()],I.prototype,"stats",2),p([f()],I.prototype,"types",2),p([f()],I.prototype,"failure",2),I=p([x("erpl-sidebar")],I);var F={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},ue=i=>(...r)=>({_$litDirective$:i,values:r}),G=class{constructor(r){}get _$AU(){return this._$AM._$AU}_$AT(r,e,t){this._$Ct=r,this._$AM=e,this._$Ci=t}_$AS(r,e){return this.update(r,e)}update(r,e){return this.render(...e)}};var{I:ai}=It,Bt=i=>i;var Vt=i=>i.strings===void 0,qt=()=>document.createComment(""),me=(i,r,e)=>{let t=i._$AA.parentNode,s=r===void 0?i._$AB:r._$AA;if(e===void 0){let n=t.insertBefore(qt(),s),o=t.insertBefore(qt(),s);e=new ai(n,o,i,i.options)}else{let n=e._$AB.nextSibling,o=e._$AM,d=o!==i;if(d){let l;e._$AQ?.(i),e._$AM=i,e._$AP!==void 0&&(l=i._$AU)!==o._$AU&&e._$AP(l)}if(n!==s||d){let l=e._$AA;for(;l!==n;){let u=Bt(l).nextSibling;Bt(t).insertBefore(l,s),l=u}}}return e},J=(i,r,e=i)=>(i._$AI(r,e),i),li={},he=(i,r=li)=>i._$AH=r,Ft=i=>i._$AH,Ue=i=>{i._$AR(),i._$AA.remove()};var ct=ue(class extends G{constructor(i){if(super(i),i.type!==F.PROPERTY&&i.type!==F.ATTRIBUTE&&i.type!==F.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!Vt(i))throw Error("`live` bindings can only contain a single expression")}render(i){return i}update(i,[r]){if(r===E||r===c)return r;let e=i.element,t=i.name;if(i.type===F.PROPERTY){if(r===e[t])return E}else if(i.type===F.BOOLEAN_ATTRIBUTE){if(!!r===e.hasAttribute(t))return E}else if(i.type===F.ATTRIBUTE&&e.getAttribute(t)===r+"")return E;return he(i),r}});var Y=class extends g{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:c}
      </div>
      <slot name="actions"></slot>
    </div>`}};Y.styles=[$,y`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],p([h()],Y.prototype,"title",2),p([h()],Y.prototype,"subtitle",2),p([h({type:Boolean,reflect:!0})],Y.prototype,"entity",2),Y=p([x("erpl-page-header")],Y);var fe=class extends g{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};fe.styles=[$,y`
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
    `],p([h({reflect:!0})],fe.prototype,"kind",2),fe=p([x("erpl-pill")],fe);var pt=["Public","Internal","Confidential"],di=["definition","owner","lob","confidentiality"],ci=i=>pt.find(r=>r.toLowerCase()===i.toLowerCase())??i,pi=i=>({definition:i.bizDefinition??"",owner:i.bizOwner??"",lob:i.bizLob??"",confidentiality:ci(i.bizConfidentiality??"")}),Ht=i=>i instanceof Error?i.message:String(i),D=class extends g{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error=""}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:t}=this;if(this.entity=void 0,this.saving=!1,this.error="",!e||!t)return;let s=()=>e===this.transport&&t===this.entityId;try{let n=await e.getEntity(t);if(!s())return;n&&(this.initial=this.draft=pi(n)),this.entity=n}catch(n){s()&&(this.error=Ht(n))}}changes(){let e={};for(let t of di){let s=this.draft[t].trim();s!==this.initial[t].trim()&&(e[t]=s)}return e}back(){N(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:t,entityId:s}=this,n=this.changes();if(!(!t||this.saving||Object.keys(n).length===0)){this.saving=!0,this.error="";try{await t.annotate(s,n),s===this.entityId&&this.back()}catch(o){s===this.entityId&&(this.error=`Save failed: ${Ht(o)}`)}finally{s===this.entityId&&(this.saving=!1)}}}edit(e){return t=>{this.draft={...this.draft,[e]:t.target.value}}}line(e,t){return a`<div>
      <label for=${e}>${t}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${ct(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,t=["",...pt,...e&&!pt.includes(e)?[e]:[]];return a`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit("confidentiality")}>
        ${t.map(s=>a`<option value=${s}>${s||"(unset)"}</option>`)}
      </select>
    </div>`}renderForm(){let e=Object.keys(this.changes()).length>0;return a`<form @submit=${this.save}>
      <div class="panel">
        <div>
          <label for="definition">Definition</label>
          <textarea
            id="definition"
            name="definition"
            rows="4"
            .value=${ct(this.draft.definition)}
            @input=${this.edit("definition")}
          ></textarea>
        </div>
        ${this.line("owner","Owner")} ${this.line("lob","Line of business")} ${this.renderSelect()}
      </div>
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
    `}};D.styles=[$,y`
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
    `],p([h({attribute:"entity-id"})],D.prototype,"entityId",2),p([C({context:k,subscribe:!0}),h({attribute:!1})],D.prototype,"transport",2),p([f()],D.prototype,"entity",2),p([f()],D.prototype,"initial",2),p([f()],D.prototype,"draft",2),p([f()],D.prototype,"saving",2),p([f()],D.prototype,"error",2),D=p([x("erpl-curate")],D);var Be=ue(class extends G{constructor(){super(...arguments),this.key=c}render(i,r){return this.key=i,r}update(i,[r,e]){return r!==this.key&&(he(i),this.key=r),e}});var zt=(i,r,e)=>{let t=new Map;for(let s=r;s<=e;s++)t.set(i[s],s);return t},Kt=ue(class extends G{constructor(i){if(super(i),i.type!==F.CHILD)throw Error("repeat() can only be used in text expressions")}dt(i,r,e){let t;e===void 0?e=r:r!==void 0&&(t=r);let s=[],n=[],o=0;for(let d of i)s[o]=t?t(d,o):o,n[o]=e(d,o),o++;return{values:n,keys:s}}render(i,r,e){return this.dt(i,r,e).values}update(i,[r,e,t]){let s=Ft(i),{values:n,keys:o}=this.dt(r,e,t);if(!Array.isArray(s))return this.ut=o,n;let d=this.ut??=[],l=[],u,v,m=0,b=s.length-1,w=0,R=n.length-1;for(;m<=b&&w<=R;)if(s[m]===null)m++;else if(s[b]===null)b--;else if(d[m]===o[w])l[w]=J(s[m],n[w]),m++,w++;else if(d[b]===o[R])l[R]=J(s[b],n[R]),b--,R--;else if(d[m]===o[R])l[R]=J(s[m],n[R]),me(i,l[R+1],s[m]),m++,R--;else if(d[b]===o[w])l[w]=J(s[b],n[w]),me(i,s[m],s[b]),b--,w++;else if(u===void 0&&(u=zt(o,w,R),v=zt(d,m,b)),u.has(d[m]))if(u.has(d[b])){let B=v.get(o[w]),We=B!==void 0?s[B]:null;if(We===null){let xt=me(i,s[m]);J(xt,n[w]),l[w]=xt}else l[w]=J(We,n[w]),me(i,s[m],We),s[B]=null;w++}else Ue(s[b]),b--;else Ue(s[m]),m++;for(;w<=R;){let B=me(i,l[R+1]);J(B,n[w]),l[w++]=B}for(;m<=b;){let B=s[m++];B!==null&&Ue(B)}return this.ut=o,he(i,l),E}});var j=class extends g{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let t=new Set(this.open);t.delete(e)||t.add(e),this.open=t}cells(e,t=""){return e.map((s,n)=>a`<div class="cell ${t}" style="flex-grow:${this.columns?.[n]??1}">${s}</div>`)}renderRow(e,t,s){let n=e.detail!==void 0&&e.detail!==null,o=n&&this.open.has(t),d=n?()=>this.toggle(t):e.onClick,l=u=>{u.target!==u.currentTarget||u.key!=="Enter"&&u.key!==" "||(u.preventDefault(),d?.())};return a`<div class="item">
      <div
        class="line row"
        role=${d?"button":c}
        tabindex=${d?"0":c}
        aria-expanded=${n?String(o):c}
        @click=${d??c}
        @keydown=${d?l:c}
      >
        ${s?a`<span class="chevron" aria-hidden="true">${n?o?"▾":"▸":""}</span>`:c}
        ${this.cells(e.cells)}
      </div>
      ${o?a`<div class="detail">${e.detail}</div>`:c}
    </div>`}render(){let e=this.rows.some(t=>t.detail!==void 0&&t.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${e?a`<span class="chevron"></span>`:c}
            ${this.cells(this.header.map(t=>t.toUpperCase()),"caps")}
          </div>`:c}
      ${Kt(this.rows,(t,s)=>t.id??`#${s}`,(t,s)=>this.renderRow(t,t.id??`#${s}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:c}
    `}};j.styles=[$,z,y`
      .line { display: flex; align-items: center; gap: var(--space-sm); min-height: 30px; padding: 5px 0; }
      .cell { flex-basis: 0; min-width: 0; overflow-wrap: anywhere; }
      .chevron { width: 12px; flex: none; color: var(--ink-subtle); }
      .head { border-bottom: 1px solid var(--line); }
      .item + .item { border-top: 1px solid var(--line); }
      .row[tabindex] { cursor: pointer; }
      .row[tabindex]:hover { background: var(--inset-bg); }
      .detail { background: var(--inset-bg); padding: var(--space-xs) var(--space-sm) var(--space-xs) 24px; }
      .empty { padding: var(--space-xs) 0; color: var(--ink-subtle); }
    `],p([h({attribute:!1})],j.prototype,"header",2),p([h({attribute:!1})],j.prototype,"rows",2),p([h({attribute:!1})],j.prototype,"columns",2),p([h({attribute:"empty-text"})],j.prototype,"emptyText",2),p([f()],j.prototype,"open",2),j=p([x("erpl-divided-table")],j);var ve=class extends g{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(e=>a`<dt class="muted">${e.label}</dt><dd class=${e.mono?"mono":""}>${e.value??""}</dd>`)}
    </dl>`}};ve.styles=[$,y`
      dl { display: grid; grid-template-columns: var(--kv-key-width, 160px) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
    `],p([h({attribute:!1})],ve.prototype,"entries",2),ve=p([x("erpl-kv-table")],ve);var oe=i=>i.filter(r=>r.value!==null&&r.value!==void 0&&r.value!=="");function qe(i,r){return i===null?null:i?r?`Yes (${r})`:"Yes":"No"}function ut(i){return i.constant!==null?`constant '${i.constant}'`:i.source??(i.isNull?"null":"")}function Wt(i){let r=Array.from({length:Math.max(i.leftFields.length,i.rightFields.length)},(t,s)=>`${i.leftFields[s]??"?"} = ${i.rightFields[s]??"?"}`).join(", "),e=Object.entries(i.properties).map(([t,s])=>`${t} ${s}`);return[r,...e].filter(Boolean).join(" · ")}function ge(i,r){return i?r?a`${i} (${r})`:i:null}function Gt(i,r){return[i.formula,i.constant!==null?`constant '${i.constant}'`:null,i.lookupObject!==null?a`${["lookup",i.lookupType].filter(Boolean).join(" ")} ${r(i.lookupObject)}`:null,[i.routineClass,i.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((t,s)=>a`${s?" · ":""}${t}`)}function Jt(i){return[i.kind,[i.className,i.method].filter(Boolean).join("=>"),i.field].filter(Boolean).join(" · ")}function Yt(i,{block:r,name:e}){let t=oe([{label:"Type",value:i.type},{label:"Source",value:ge(e(i.sourceName),i.sourceType),mono:!0},{label:"Source system",value:i.sourceSystem,mono:!0},{label:"Target",value:ge(e(i.targetName),i.targetType),mono:!0},{label:"Update mode",value:i.updateMode},{label:"Semantic group",value:i.semanticGroup.join(", "),mono:!0},{label:"Filter routine",value:i.filterRoutine,mono:!0},...i.settings.map(([n,o])=>({label:n,value:o,mono:!0})),{label:"Program flow",value:i.flow.join(" → ")}]),s=i.filters.map((n,o)=>({id:`filter-${o}`,cells:[a`<span class="mono">${n.field}</span>`,a`<span class="mono">${n.condition}</span>`,n.selected?"Yes":""],detail:n.routine?a`<pre class="mono" style="margin:0;overflow-x:auto">${n.routine}</pre>`:void 0}));return[r("dtp","Data transfer process",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`),s.length?r("dtp-filters","Filters",a`<erpl-divided-table
          .header=${["Field","Selection","Selected"]}
          .columns=${[2,4,1]}
          .rows=${s}
        ></erpl-divided-table>`):c]}function Qt(i,{block:r}){let e=oe([{label:"Source system",value:i.sourceSystem,mono:!0},{label:"Type",value:i.type},{label:"Delta process",value:i.deltaProcess,mono:!0},{label:"Application component",value:i.applicationComponent,mono:!0},{label:"Adapter",value:i.adapter,mono:!0},...i.delta.map(([n,o])=>({label:n,value:o,mono:!0}))]),t=i.segments.map(n=>({id:n.id,cells:[a`<span class="mono">${n.id}</span>`,n.description,[n.psaVersion&&`PSA version ${n.psaVersion}`,(n.dateFrom||n.dateTo)&&`valid ${n.dateFrom??""} – ${n.dateTo??""}`,n.language&&`language ${n.language}`].filter(Boolean).join(" · ")]})),s=i.fields.map(n=>({id:n.name,cells:[a`<span class="mono">${n.name}</span>`,n.dataType,a`<span class="mono">${n.conversion}</span>`,n.transfer===null?"":n.transfer?"Yes":"No"]}));return[r("rsds","DataSource",a`<erpl-kv-table .entries=${e}></erpl-kv-table>`),t.length?r("segments","Segments",a`<erpl-divided-table
          .header=${["Segment","Description","Technical"]}
          .columns=${[1,2,4]}
          .rows=${t}
        ></erpl-divided-table>`):c,s.length?r("rsds-fields","Transfer and conversion",a`<erpl-divided-table
          .header=${["Field","Type","Conversion","Transfer"]}
          .columns=${[3,1,1,1]}
          .rows=${s}
        ></erpl-divided-table>`):c]}var ui={rows:"Rows",columns:"Columns",free:"Free"},mi={CharacteristicValue:"characteristic value",HierarchyNodes:"hierarchy nodes",Hierarchy:"hierarchy",Formula:"formula",Text:"text",SingleValue:"single value",SeveralSingleValues:"several single values",Interval:"interval",SelectionOption:"selection option",Optional:"optional",Mandatory:"mandatory",MandatoryWithInitial:"mandatory, initial allowed",UserEntry:"manual entry",SAPExit:"SAP exit",CustomerExit:"customer exit",ReplacementPath:"replacement path",Authorization:"authorization"},Xt=(...i)=>i.filter(Boolean).map(r=>mi[r]??r).join(" · "),ae=i=>a`<span class="mono">${i}</span>`,hi=(i,{name:r})=>({id:i.name,cells:[a`<div class="mono">${i.name}</div>${i.description?a`<div class="meta">${i.description}</div>`:c}`,ae(r(i.infoObject)),Xt(i.type,i.represents),Xt(i.inputType,i.processing),ae(i.defaults.join(", "))]});function Zt(i,r){let{block:e,name:t}=r,s=(n,o,d,l,u)=>u.length?e(n,o,a`<erpl-divided-table
          .header=${d}
          .columns=${l}
          .rows=${u}
        ></erpl-divided-table>`):c;return[e("query","Query",a`<erpl-kv-table
      .entries=${i.infoProvider?[{label:"Provider",value:t(i.infoProvider),mono:!0}]:[]}
    ></erpl-kv-table>`),s("axes","Rows, columns, free characteristics",["Axis","Characteristic","Description"],[1,3,4],i.characteristics.map(n=>({id:`${n.axis}/${n.name}`,cells:[ui[n.axis],ae(n.structure?n.name:t(n.name)),n.title]}))),s("filters","Filters and default values",["Characteristic","Selection","Kind"],[2,5,1],i.filters.map((n,o)=>({id:`${o}/${n.name}`,cells:[ae(t(n.name)),ae(n.condition),n.kind]}))),s("variables","Variables",["Variable","InfoObject","Type","Entry","Default"],[6,5,5,5,3],i.variables.map(n=>hi(n,r))),s("keyfigures","Key figures",["Key figure","Kind","Definition"],[6,3,10],i.keyFigures.map((n,o)=>({id:`${o}/${n.name}`,cells:[n.name,n.kind,ae(n.exception&&!n.definition?.includes("[exception")?`${n.definition??""} [exception: ${n.exception}]`:n.definition)]}))),s("conditions","Conditions and exceptions",["Name","Kind","Rule"],[3,2,4],i.conditions.map((n,o)=>({id:`${o}/${n.name}`,cells:[n.name,n.active?n.kind:`${n.kind} (inactive)`,ae(n.rules.join("; "))]})))]}var Ve=()=>({refs:new Map,inputs:new Map});var fi=new Set(["lineage","xref","elem-provider"]);async function er(i){let r=await i(),e=[...r.edges];for(;r.nextCursor!==null;)r=await i(r.nextCursor),e.push(...r.edges);return e}async function tr(i,r){let e=Ve(),{id:t,bw:s}=r,n=s&&(s.query||s.trfn||s.dtp);if(!s||!(s.infoObject||s.hcpr||n))return e;let o=async()=>{let l=await er(u=>i.edgesFrom(t,{maxResults:500,cursor:u}));for(let u of l)u.resolution==="resolved"&&u.toTechnicalName&&e.refs.set(u.toTechnicalName,u.toId)},d=async()=>{let l=await er(u=>i.whereUsed(t,{maxResults:500,cursor:u}));for(let u of l)u.fromTechnicalName&&(u.kind==="hcpr_input"?e.inputs.set(u.fromTechnicalName,u.fromId):n&&fi.has(u.kind)&&e.refs.set(u.fromTechnicalName,u.fromId))};return await Promise.allSettled([o(),s.hcpr||n?d():Promise.resolve()]),e}var vi=200,gi={NAV:"navigation",DIS:"display"},U=class extends g{constructor(){super(...arguments);this.references=Ve();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:t}=this;if(this.references=Ve(),!e||!t)return;let s=await tr(t,e);e===this.entity&&t===this.transport&&(this.references=s)}name(e,t=this.references.refs){if(!e)return e;let s=t.get(e);if(!s)return e;let n={name:"entity",id:s};return a`<a href=${A(n)} @click=${o=>_(this,o,n)}>${e}</a>`}block(e,t,s){return a`<section data-block=${e}>
      <erpl-section-label .text=${t}></erpl-section-label>
      ${s}
    </section>`}unread(e){if(e.schemaComplete)return c;let t=Math.max(e.unknownPartsTotal,e.unknownParts.length),s=t?`${t} ${t===1?"part":"parts"} not read`:"Some parts not read",n=t-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${s} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul class="mono">${e.unknownParts.map(o=>a`<li>${o}</li>`)}</ul>
            ${n>0?a`<p class="meta">… and ${n} more</p>`:c}`:c}
    </div>`}infoObject(e){let t=e.stockCoverage,s=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),n=(u,v)=>({label:u,value:v&&this.name(v),mono:!0}),o=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:n("Reference characteristic",e.exceptionRefIobj),d=oe([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},o,n("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},n("Inflow",e.inflowIobj),n("Outflow",e.outflowIobj),n("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:t?.periods},{label:"Stock coverage calculation",value:t?.calculationType},n("Stock key figure",t?.stockKeyfigure??null),n("Demand key figure",t?.demandKeyfigure??null),{label:"Time granularity",value:t?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((u,v)=>a`${v?", ":""}${this.name(u)}`):null,mono:!0},{label:"Master data",value:qe(e.hasMasterData)},{label:"Texts",value:qe(e.hasTexts,s)},{label:"Hierarchies",value:qe(e.hasHierarchies,e.hierarchyTimeDependency)}]),l=e.attributes.map(u=>({id:u.name,cells:[a`<span class="mono">${this.name(u.name)}</span>`,[u.type&&(gi[u.type]??u.type),u.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${u.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${d}></erpl-kv-table>`)}
      ${l.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${l}
          ></erpl-divided-table>`):c}
    `}nodes(e){let t=[...e.nodes];for(let{node:s}of e.inputs)t.some(n=>n.name===s)||t.push({name:s,type:null,isDefault:!1,joins:[]});return t.map(s=>{let n=e.inputs.filter(o=>o.node===s.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(e.mappings.filter(d=>d.node===s.name&&d.input===o.input).length)]}));return this.block(`node-${s.name}`,`${s.type??"node"} ${s.name}`,a`
        ${s.joins.map(o=>a`<p class="join mono">Join: ${Wt(o)}</p>`)}
        ${n.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${n}
            ></erpl-divided-table>`:c}
      `)})}mappings(e){if(!e.mappings.length)return c;let t=this.filter.trim().toLowerCase(),s=t?e.mappings.filter(l=>[l.target,ut(l),l.input,l.node].some(u=>u.toLowerCase().includes(t))):e.mappings,n=new Set(e.mappings.map(l=>l.node)).size>1,o=s.slice(0,vi).map(l=>({id:`${l.node}/${l.input}/${l.target}`,cells:[a`<span class="mono">${this.name(l.target)}</span>`,a`<span class="mono">← ${ut(l)}</span>`,a`<span class="mono muted">${l.input}</span>`,...n?[a`<span class="mono muted">${l.node}</span>`]:[]]})),d=s.length-o.length;return this.block("mappings","Mappings",a`
      <input
        type="search"
        aria-label="Filter mappings"
        placeholder="Filter ${e.mappings.length} mappings by field or input"
        .value=${this.filter}
        @input=${l=>this.filter=l.target.value}
      />
      <erpl-divided-table
        .header=${["Target","Source","Input",...n?["Node"]:[]]}
        .rows=${o}
        empty-text="No mapping matches"
      ></erpl-divided-table>
      ${d>0?a`<p class="meta">${d} more — narrow the filter.</p>`:c}
    `)}transformation(e){let t=oe([{label:"Source",value:ge(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:ge(this.name(e.targetName),e.targetType),mono:!0}]),s=e.rules.map((o,d)=>({id:`rule-${d}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${Gt(o,l=>this.name(l))}</span>`]})),n=e.routines.map((o,d)=>({id:`routine-${d}`,cells:[a`<span class="mono">${Jt(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`)}
      ${s.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${s}
          ></erpl-divided-table>`):c}
      ${n.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${n}></erpl-divided-table>`):c}
    `}other(e){if(e.infoObject||e.adso||e.hcpr||e.trfn||e.query||e.dtp||e.rsds)return c;let t=Object.keys(e.raw).filter(s=>s!=="schema_complete"&&!s.startsWith("unknown_parts"));return t.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${t.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):c}render(){let e=this.entity?.bw;if(!e)return c;let t=e.adso?oe([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[],s={block:(n,o,d)=>this.block(n,o,d),name:n=>this.name(n)};return a`
      ${this.unread(e)}
      ${e.query?Zt(e.query,s):c}
      ${e.dtp?Yt(e.dtp,s):c}
      ${e.rsds?Qt(e.rsds,s):c}
      ${e.infoObject?this.infoObject(e.infoObject):c}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`):c}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:c}
      ${e.trfn?this.transformation(e.trfn):c}
      ${this.other(e)}
    `}};U.styles=[$,y`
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
    `],p([h({attribute:!1})],U.prototype,"entity",2),p([C({context:k,subscribe:!0}),h({attribute:!1})],U.prototype,"transport",2),p([f()],U.prototype,"references",2),p([f()],U.prototype,"filter",2),p([f()],U.prototype,"showUnread",2),U=p([x("erpl-bw-section")],U);var mt=i=>typeof i=="object"&&i!==null&&!Array.isArray(i);var rr=i=>Array.isArray(i)?i.filter(mt):[],H=i=>typeof i=="string"?i:null;function Fe(i,r){let e=s=>Date.UTC(s.getFullYear(),s.getMonth(),s.getDate()),t=Math.round((e(r)-e(i))/864e5);return t===0?"today":t===1?"yesterday":t>1&&t<=7?`${t} days ago`:new Date(e(i)).toISOString().slice(0,10)}function ir(i){return["changed","added","removed","unchanged"].filter(e=>(i[e]??0)>0).map(e=>`${i[e]} ${e}`).join(" · ")||"No changes"}var bi={uses:"uses",uses_iobj:"uses",unit_of:"Unit",exception_ref:"Exception aggregation reference",hcpr_input:"Input",reference:"Reference characteristic",noncumulative_flow:"Non-cumulative flow",trfn_lookup:"Lookup",lineage:"Data flow",xref:"Cross-reference","elem-provider":"Query provider",fk:"Foreign key"};function He(i){let r=i.replace(/[_-]+/g," ");return bi[i]??r.charAt(0).toUpperCase()+r.slice(1)}var yi=7;function nr(i){if(!i)return null;let r=new Date(i.replace(" ","T"));return Number.isNaN(r.getTime())?null:r}function or(i,r){let e=nr(i.extractedAt);return[i.domain,i.objectType,i.technicalName,e&&`extracted ${Fe(e,r)}`].filter(Boolean).join(" · ")}function ar(i,r){if(i.bw&&(!i.bw.schemaComplete||i.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(i.isCurated)return{kind:"success",label:"Curated"};let e=nr(i.extractedAt),t=s=>Date.UTC(s.getFullYear(),s.getMonth(),s.getDate());return e&&(t(r)-t(e))/864e5>yi?{kind:"neutral",label:"Stale"}:null}var xi=["Public","Internal","Confidential"];function $i(i){return xi.find(e=>e.toLowerCase()===i?.toLowerCase())??i}var lr=i=>i.filter(r=>!!r.value);function dr(i){return lr([{label:"Definition",value:i.bizDefinition},{label:"Owner",value:i.bizOwner},{label:"Line of business",value:i.bizLob},{label:"Confidentiality",value:$i(i.bizConfidentiality)},{label:"Curated by",value:i.bizCuratedBy},{label:"Curated at",value:i.bizCuratedAt?.slice(0,16)}])}function cr(i){if(!i.dataType)return"";let r=i.notes?.precision,e=i.length??(typeof r=="number"?r:null);return e===null?i.dataType:`${i.dataType}(${i.decimals?`${e},${i.decimals}`:e})`}function wi(i){return mt(i)?[[i.low,i.high].filter(e=>e!==void 0&&e!=="").join(" – "),i.text].filter(Boolean).join(" "):String(i)}var ki=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function Ci(i){return i.annotations?i.annotations.map(String):Object.entries(i.notes??{}).filter(([r,e])=>!ki.has(r)&&!(r==="info_object"&&e===i.name)).map(([r,e])=>`${r}: ${typeof e=="object"?JSON.stringify(e):e}`)}var sr=i=>i.length?a`${i.map(r=>a`<div>${r}</div>`)}`:null;function pr(i){return lr([{label:"Check table",value:i.checkTable,mono:!0},{label:"Fixed values",value:sr((i.fixedValues??[]).map(wi))},{label:"Aggregation",value:i.aggregation},{label:"Unit",value:i.unit,mono:!0},{label:"Exception aggregation",value:i.exceptionAggregation},{label:"Non-cumulative",value:i.nonCumulative?"Yes":null},{label:"Formula",value:i.formula,mono:!0},{label:"Source expression",value:i.sourceExpression,mono:!0},{label:"Annotations",value:sr(Ci(i)),mono:!0}])}var L=class extends g{constructor(){super(...arguments);this.entityId="";this.readOnly=!1;this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let t=this.renderRoot.querySelector(".more");t&&!e.composedPath().includes(t)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let t=await this.transport.getEntity(this.entityId);e===this.request&&(this.entity=t)}catch(t){e===this.request&&(this.failure=t instanceof Error?t.message:String(t))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,t){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,N(this,t)}}>${e}</button>`}link(e,t,s=""){return a`<a class=${s} href=${A(e)}
      @click=${n=>_(this,n,e)}>${t}</a>`}renderHeader(e,t){let s=ar(e,t);return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}>
        ${s?a`<erpl-pill slot="pill" kind=${s.kind}>${s.label}</erpl-pill>`:c}
        ${this.readOnly?c:a`<div slot="actions" class="actions">
          ${this.link({name:"curate",id:e.id},"Curate","primary")}
          <div class="more" @keydown=${this.closeMenu}>
            <button aria-label="More actions" aria-haspopup="menu" aria-expanded=${String(this.menuOpen)}
              @click=${()=>this.menuOpen=!this.menuOpen}>…</button>
            ${this.menuOpen?a`<div role="menu">
                  ${this.menuItem("Export",{name:"feed"})}
                  ${this.menuItem("Relationships",{name:"relate",id:e.id})}
                </div>`:c}
          </div>
        </div>`}
      </erpl-page-header>
      <div class="subtitle mono">${or(e,t)}</div>
    </header>`}renderContext(e){let t=dr(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${t.length?a`<erpl-kv-table .entries=${t}></erpl-kv-table>`:a`<p class="muted">Not curated yet${this.readOnly?c:a` · ${this.link({name:"curate",id:e.id},"Add business context")}`}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return c;let t=e.fields.map(s=>{let n=pr(s);return{id:s.name,cells:[a`<span class="mono">${s.name}</span>${s.isKey?a` <span class="meta">key</span>`:c}`,s.role?.replace(/_/g," ")??"",a`<span class="mono">${cr(s)}</span>`,s.description??""],detail:n.length?a`<erpl-kv-table .entries=${n}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${Be(e.id,a`<erpl-divided-table .header=${["Name","Role","Type","Description"]}
          .columns=${[3,2,2,4]} .rows=${t}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.entity;if(e===void 0)return a`<p class="note">Loading…</p>`;if(e===null)return a`<p class="note">This entity is not in the catalog.</p>`;let t=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(e,t)} ${this.renderContext(e)}
      ${e.bw?a`<erpl-bw-section .entity=${e} .transport=${this.transport}></erpl-bw-section>`:c}
      ${this.renderFields(e)}
    </div>`}};L.styles=[$,y`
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
    `],p([h({attribute:"entity-id"})],L.prototype,"entityId",2),p([C({context:k,subscribe:!0}),h({attribute:!1})],L.prototype,"transport",2),p([h({attribute:"read-only",type:Boolean})],L.prototype,"readOnly",2),p([h({attribute:!1})],L.prototype,"now",2),p([f()],L.prototype,"entity",2),p([f()],L.prototype,"failure",2),p([f()],L.prototype,"menuOpen",2),L=p([x("erpl-entity-page")],L);var mr="http://www.w3.org/2000/svg",ur="http://www.w3.org/1999/xlink",Ri=new Set(["svg","g","defs","desc","title","rect","circle","ellipse","line","polyline","polygon","path","text","tspan","marker","linearGradient","radialGradient","stop","clipPath","pattern","mask"]);function Si(i){return!/url\s*\((?!\s*["']?\s*#)/i.test(i)}function Ai(i){let r=i.localName.toLowerCase(),e=i.value;return i.name.toLowerCase().startsWith("on")||r.startsWith("on")||i.name==="xmlns"||i.name.startsWith("xmlns:")||i.name.startsWith("xml:")?!1:r==="href"||r.endsWith(":href")||r==="src"?e.trim().startsWith("#"):r==="style"&&(e.includes("\\")||e.includes("@"))?!1:Si(e)}function hr(i){let r=document.createElementNS(mr,i.localName);for(let e of i.attributes)Ai(e)&&(e.namespaceURI===ur?r.setAttributeNS(ur,e.name,e.value):e.name.includes(":")||r.setAttribute(e.name,e.value));for(let e of i.childNodes)e.nodeType===Node.TEXT_NODE?r.append(e.textContent??""):e.nodeType===Node.ELEMENT_NODE&&fr(e)&&r.append(hr(e));return r}var fr=i=>(i.namespaceURI===mr||i.namespaceURI===null)&&Ri.has(i.localName);function vr(i){let r=new DOMParser().parseFromString(i,"image/svg+xml"),e=r.documentElement;return!e||e.localName!=="svg"||!fr(e)||r.getElementsByTagName("parsererror").length?null:hr(e)}var Ti="erpl-graph-state",gr="(prefers-color-scheme: dark)";function _i(){let i=document.documentElement.dataset.theme;return i==="light"||i==="dark"?i:window.matchMedia?.(gr).matches?"dark":"light"}var O=class extends g{constructor(){super(...arguments);this.entityId="";this.direction="both";this.depth=3;this.thumbnail=!1;this.unavailable="";this.request=0;this.onScheme=()=>void this.load()}connectedCallback(){super.connectedCallback(),this.scheme=window.matchMedia?.(gr),this.scheme?.addEventListener("change",this.onScheme)}disconnectedCallback(){this.scheme?.removeEventListener("change",this.onScheme),super.disconnectedCallback()}willUpdate(e){["entityId","direction","depth","transport"].some(t=>e.has(t))&&(this.picture=void 0,this.unavailable="",this.load())}updated(){let e=this.unavailable?"none":this.picture?this.picture.diagram.edges.length?"ready":"empty":"loading";this.dataset.state!==e&&(this.dataset.state=e,this.dispatchEvent(new CustomEvent(Ti,{detail:e})))}async load(){let e=++this.request,{transport:t,entityId:s,direction:n,depth:o}=this;if(!(!t||!s))try{let d=await t.lineageDiagram(s,{direction:n,maxDepth:o,variant:_i()});if(e!==this.request)return;let l=d.renderer!=="none"&&d.svg?vr(d.svg):null;if(!l){this.picture=void 0,this.unavailable=d.reason??"the server sent no picture";return}this.unavailable="",this.picture={diagram:d,svg:this.prepare(l,d)}}catch(d){if(e!==this.request)return;this.picture=void 0,this.unavailable=d instanceof Error?d.message:String(d)}}prepare(e,t){let s=Number.parseFloat(e.getAttribute("width")??"")||0;e.removeAttribute("height"),e.setAttribute("width","100%"),s&&!this.thumbnail&&(e.style.minWidth=`${s}px`,e.style.maxWidth=`${s*1.25}px`),e.setAttribute("role","group"),e.setAttribute("aria-label",e.getAttribute("data-summary")??"Lineage diagram");let n=new Map(t.nodes.map(o=>[o.id,o]));for(let o of e.querySelectorAll("rect[data-node]")){let d=n.get(o.getAttribute("data-node"));if(!d||(d.id===this.entityId&&(o.classList.add("current"),o.setAttribute("aria-current","true")),this.thumbnail))continue;o.setAttribute("tabindex","0"),o.setAttribute("role","link");let l=d.displayName===d.technicalName?"":d.displayName;o.setAttribute("aria-label",[d.technicalName,d.objectType,l].filter(Boolean).join(", "))}return e}open(e){let s=e.target.closest("rect[data-node]")?.getAttribute("data-node");this.thumbnail||!s||!this.picture?.diagram.nodes.some(n=>n.id===s)||(e.preventDefault(),N(this,{name:"entity",id:s}))}onKey(e){(e.key==="Enter"||e.key===" ")&&this.open(e)}render(){if(this.unavailable)return this.thumbnail?c:a`<p class="meta note">No graph: ${this.unavailable}</p><slot name="fallback"></slot>`;let e=this.picture;if(!e)return this.transport&&this.entityId?a`<p class="meta">Loading…</p>`:c;let{diagram:t,svg:s}=e;if(this.thumbnail){let n={name:"relate",id:this.entityId,lens:"lineage",view:"graph"};return a`<a href=${A(n)} aria-label="Open the lineage graph"
        @click=${o=>_(this,o,n)}><div class="canvas">${s}</div></a>`}return a`<div class="canvas" @click=${this.open} @keydown=${this.onKey}>${s}</div>
      ${t.edges.length?c:a`<p class="meta note">No data flow is recorded for this entity.</p>`}
      ${t.truncated?a`<p class="meta note">Not everything is shown: the lineage goes on beyond this graph.</p>`:c}`}};O.styles=[$,y`
      .canvas { overflow: auto; }
      .canvas > svg { display: block; height: auto; margin: 0 auto; }
      rect[data-node] { cursor: pointer; }
      rect[data-node]:hover { stroke: var(--primary); stroke-width: 2px; }
      rect[data-node].current { fill: var(--primary-soft); stroke: var(--primary); stroke-width: 2.5px; }
      rect[data-node]:focus-visible { outline: none; stroke: var(--primary); stroke-width: 4px; }
      :host([thumbnail]) rect[data-node] { pointer-events: none; }
      a { display: block; }
      .note { margin-top: var(--space-xs); }
    `],p([h({attribute:"entity-id"})],O.prototype,"entityId",2),p([h()],O.prototype,"direction",2),p([h({type:Number})],O.prototype,"depth",2),p([h({type:Boolean,reflect:!0})],O.prototype,"thumbnail",2),p([C({context:k,subscribe:!0}),h({attribute:!1})],O.prototype,"transport",2),p([f()],O.prototype,"picture",2),p([f()],O.prototype,"unavailable",2),O=p([x("erpl-lineage-graph")],O);var Ei=new Set(["hcpr_input","lineage","field_mapping","xref","elem-provider"]);function ht(i){return Ei.has(i.kind)||i.kind==="uses"&&i.fromObjectType!=="FUGR/FF"}var Se=i=>ht(i)?0:1;function ze(i,r,e){let t=i==="depends-on";return[...r.filter(s=>ht(s)!==t).map(s=>({edge:s,side:"to"})),...e.filter(s=>ht(s)===t).map(s=>({edge:s,side:"from"}))]}function br(i){let r=e=>H(e)?.slice(0,16);return[{label:"System",value:H(i.system_sid)},{label:i.domain==="BW"?"InfoArea":"Package",value:H(i.package_or_infoarea)},{label:"Changed by",value:H(i.changed_by)},{label:"Changed at",value:r(i.changed_at)},{label:"Extracted",value:r(i.extracted_at)}].filter(e=>!!e.value)}async function ft(i){let r=await i(),e=[...r.edges];for(;r.nextCursor!==null;)r=await i(r.nextCursor),e.push(...r.edges);return e}var yr=(i,r)=>i.name<r.name?-1:i.name>r.name?1:i.what<r.what?-1:i.what>r.what?1:0;function xr(i,r,e){let t=r==="from"?i.fromId:i.toId,s=r==="from"?i.fromTechnicalName:i.toTechnicalName,n=r==="from"?i.fromDisplayName:i.toDisplayName;return{id:s===null?null:t,name:s??t,what:e,title:s===null?"Not in the catalog":n&&n!==s?n:void 0,unsure:s===null}}function $r(i){return[...new Map(i.map(({edge:e,side:t})=>[`${t==="from"?e.fromId:e.toId} ${e.kind}`,{rank:Se(e),row:xr(e,t,He(e.kind))}])).values()].sort((e,t)=>e.rank-t.rank||yr(e.row,t.row)).map(({row:e})=>e)}function wr(i,r){let e=new Map;for(let t of i){let s=t.depth??1,n=e.get(t.toId);t.toId!==r&&(!n||s<(n.depth??1))&&e.set(t.toId,t)}return[...e.values()].map(t=>({edge:t,depth:t.depth??1})).map(({edge:t,depth:s})=>({depth:s,row:xr(t,"to",`${s} ${s===1?"hop":"hops"}`)})).sort((t,s)=>t.depth-s.depth||yr(t.row,s.row)).map(({row:t})=>t)}var kr=500,Cr=3,Pi=2,Rr=20,P=class extends g{constructor(){super(...arguments);this.entityId="";this.noLineage=!1;this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.pictured=!1;this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1,this.pictured=!1;let{transport:t,entityId:s}=this;if(!t||!s)return;let n=async(l,u)=>{try{let v=await u();e===this.request&&(this.loaded={...this.loaded,[l]:v})}catch(v){let m=v instanceof Error?v.message:String(v);e===this.request&&(this.failures={...this.failures,[l]:m})}};n("provenance",async()=>br(await t.callTool("catalog_get",{id:s})));let o=Promise.all([ft(l=>t.edgesFrom(s,{maxResults:kr,cursor:l})),ft(l=>t.whereUsed(s,{maxResults:kr,cursor:l}))]),d=async l=>$r(ze(l,...await o));n("depends-on",()=>d("depends-on")),n("used-by",()=>d("used-by")),n("downstream",async()=>{let l=await t.lineage(s,{maxDepth:Cr});return e===this.request&&(this.truncated=l.truncated),wr(l.chain,s)}),n("drivers",async()=>(await t.driverTree(s)).filter(l=>l.formula).map(l=>({id:null,name:l.name,what:l.formula,mono:!0})))}renderRow(e){let t=e.id===null?null:{name:"entity",id:e.id},s=t?a`<a class="name mono" href=${A(t)}
          @click=${n=>_(this,n,t)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"} ${e.unsure?"unsure":""}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line">${s}<span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:c}
    </li>`}renderList(e,t){if(!t.length)return a`<p class="muted">None</p>`;let s=this.expanded.has(e)||t.length<=Rr;return a`<ul>${(s?t:t.slice(0,Rr)).map(n=>this.renderRow(n))}</ul>
      ${s?c:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${t.length}</button>`}`}renderSection(e,t,s,n){let o=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${t}></erpl-section-label>
      ${o!==void 0?a`<p class="error" role="alert">Could not load: ${o}</p>`:s===void 0?a`<p class="muted">Loading…</p>`:n(s)}
    </section>`}renderRows(e,t){return this.renderSection(e,t,this.loaded[e],s=>this.renderList(e,s))}render(){if(!this.entityId||!this.transport)return c;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,t=>a`<erpl-kv-table .entries=${t}></erpl-kv-table>`)}
      ${this.noLineage?c:a`<section data-section="lineage" ?hidden=${!this.pictured}>
            ${this.pictured?a`<erpl-section-label text="Lineage"></erpl-section-label>`:c}
            <erpl-lineage-graph thumbnail entity-id=${this.entityId} direction="both" depth=${Pi}
              .transport=${this.transport}
              @erpl-graph-state=${t=>this.pictured=t.detail==="ready"}
            ></erpl-lineage-graph>
          </section>`}
      ${this.renderRows("depends-on","Depends on")} ${this.renderRows("used-by","Used by")}
      ${this.renderSection("downstream","Downstream",this.loaded.downstream,t=>a`${this.renderList("downstream",t)}
          ${this.truncated?a`<p class="meta">The data flow continues beyond ${Cr} hops.</p>`:c}`)}
      ${e?this.renderRows("drivers","Drivers"):c}`}};P.styles=[$,y`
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
    `],p([h({attribute:"entity-id"})],P.prototype,"entityId",2),p([h({type:Boolean,attribute:"no-lineage"})],P.prototype,"noLineage",2),p([C({context:k,subscribe:!0}),h({attribute:!1})],P.prototype,"transport",2),p([f()],P.prototype,"loaded",2),p([f()],P.prototype,"failures",2),p([f()],P.prototype,"expanded",2),p([f()],P.prototype,"truncated",2),p([f()],P.prototype,"pictured",2),P=p([x("erpl-entity-rail")],P);var Ni=100,Di=50,Li=150,S=class extends g{constructor(){super(...arguments);this.selectedId="";this.domain="";this.query="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.error="";this.searches=0}willUpdate(e){e.has("transport")&&(this.types=void 0,this.listings=new Map,this.loadTree()),e.has("query")&&this.query&&(this.text=this.query.trim()),(e.has("transport")||e.has("domain")||e.has("query"))&&this.text&&this.runSearch()}disconnectedCallback(){super.disconnectedCallback(),clearTimeout(this.timer),this.timer=void 0}async attempt(e){this.error="";try{await e()}catch(t){this.error=t instanceof Error?t.message:String(t)}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[t,s]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=t,this.subtypes=s)})}loadRows(e,t){let s=this.transport;if(s)return this.attempt(async()=>{let n=this.listings.get(e),o=await s.search("",{...t,maxResults:Ni,cursor:n?.nextCursor??void 0});s!==this.transport||this.listings.get(e)!==n||(this.listings=new Map(this.listings).set(e,{entities:[...n?.entities??[],...o.hits.map(d=>d.entity)],nextCursor:o.hasMore?o.nextCursor:null}))})}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let t=++this.searches,s=this.transport,n=this.text,o=e?this.hits:null;if(!n||!s){this.hits=null,this.error="";return}await this.attempt(async()=>{let d=await s.search(n,{domain:this.domain||void 0,maxResults:Di,cursor:o?.nextCursor??void 0});t===this.searches&&(this.hits={entities:[...o?.entities??[],...d.hits.map(l=>l.entity)],nextCursor:d.hasMore?d.nextCursor:null})})}onInput(){this.text=this.input.value.trim(),clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),Li)}toggle(e,t){let s=new Set(this.toggled);s.delete(e)||s.add(e),this.toggled=s,t&&s.has(e)&&!this.listings.has(e)&&t()}onKeyDown(e){let t=[...this.renderRoot.querySelectorAll("[data-item]")],s=e.composedPath()[0],n=t.indexOf(s),{key:o}=e;if(o==="ArrowDown")t[Math.min(n+1,t.length-1)]?.focus();else if(o==="ArrowUp"&&n>=0)(t[n-1]??this.input).focus();else if(o==="Enter"&&s===this.input)this.timer!==void 0?this.runSearch():this.hits?.entities[0]&&N(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&s.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&s.getAttribute("aria-expanded")==="true")s.click();else return;e.preventDefault()}renderRow(e,t){let s={name:"entity",id:e.id},n=e.displayName&&e.displayName!==e.technicalName;return a`<a
      class="item row level-${t}"
      data-item
      href=${A(s)}
      aria-current=${e.id===this.selectedId?"page":c}
      @click=${o=>_(this,o,s)}
    >
      <span class="mono">${e.technicalName}</span>
      ${n?a`<span class="meta" title=${e.displayName}>${e.displayName}</span>`:c}
    </a>`}renderMore(e,t){return a`<button class="item more level-${e}" data-item @click=${t}>Show more</button>`}renderNode(e,t,s,n,o,d){return a`<button
      class="item node level-${n}"
      data-item
      aria-expanded=${String(o)}
      @click=${()=>this.toggle(e,d)}
    >
      <span class="name">${t}</span><span class="meta">${s}</span>
    </button>`}renderListing(e,t,s,n){let o=this.listings.get(e);if(!o)return c;let d=n?o.entities.filter(n):o.entities;return a`${d.map(l=>this.renderRow(l,s))}
    ${o.nextCursor!==null?this.renderMore(s,()=>this.loadRows(e,t)):c}`}renderType({domain:e,objectType:t,count:s}){let n=`${e}/${t}`,o=this.toggled.has(n),d={domain:e,objectType:t},l=this.subtypes.filter(m=>m.domain===e&&m.objectType===t),u=s>l.reduce((m,b)=>m+b.count,0),v=u?()=>this.loadRows(n,d):void 0;return a`${this.renderNode(n,t,s,1,o,v)}
    ${o?a`${l.map(m=>{let b=`${n}/${m.objectSubtype}`,w={...d,objectSubtype:m.objectSubtype},R=this.toggled.has(b);return a`${this.renderNode(b,m.objectSubtype,m.count,2,R,()=>this.loadRows(b,w))}
          ${R?this.renderListing(b,w,3):c}`})}
        ${u?this.renderListing(n,d,2,m=>!m.objectSubtype):c}`:c}`}renderTree(){if(!this.types)return c;let e=this.types.filter(t=>!this.domain||t.domain===this.domain);return e.length?[...new Set(e.map(t=>t.domain))].map(t=>{let s=e.filter(d=>d.domain===t),n=!this.toggled.has(t),o=s.reduce((d,l)=>d+l.count,0);return a`${this.renderNode(t,t,o,0,n)}
      ${n?s.map(d=>this.renderType(d)):c}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderHits(e){return e.entities.length?a`${e.entities.map(t=>this.renderRow(t,0))}
    ${e.nextCursor!==null?this.renderMore(0,()=>this.runSearch(!0)):c}`:a`<p class="note">Nothing matches.</p>`}render(){return a`<div class="top">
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
            <a href=${A({name:"discover"})} @click=${e=>_(this,e,{name:"discover"})}>All domains</a>
          </div>`:c}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};S.styles=[$,y`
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
    `],p([h({attribute:"selected-id"})],S.prototype,"selectedId",2),p([h()],S.prototype,"domain",2),p([h()],S.prototype,"query",2),p([C({context:k,subscribe:!0}),h({attribute:!1})],S.prototype,"transport",2),p([f()],S.prototype,"types",2),p([f()],S.prototype,"subtypes",2),p([f()],S.prototype,"toggled",2),p([f()],S.prototype,"listings",2),p([f()],S.prototype,"text",2),p([f()],S.prototype,"hits",2),p([f()],S.prototype,"error",2),p([Ut("input")],S.prototype,"input",2),S=p([x("erpl-catalog-explorer")],S);var Q=class extends g{constructor(){super(...arguments);this.selectedId="";this.domain=""}render(){return a`<erpl-catalog-explorer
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
      </div>`}};Q.styles=[$,y`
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
    `],p([h({attribute:"selected-id"})],Q.prototype,"selectedId",2),p([h()],Q.prototype,"domain",2),p([C({context:k,subscribe:!0}),h({attribute:!1})],Q.prototype,"transport",2),Q=p([x("erpl-discover")],Q);var Ar=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],Ke=(i,r)=>i<r?-1:i>r?1:0;function Tr(i){let r=new Map;for(let e of i){let t=H(e.package_or_infoarea);if(!t)continue;let s=H(e.domain)??"",n=s==="BW",o=H(e.system_sid)??"",d=`${n?"infoarea":"package"} ${o} ${t}`,l=r.get(d)??{key:d,name:t,infoarea:n,sid:o,domains:[],count:0};l.domains.includes(s)||(l.domains=[...l.domains,s].sort(Ke)),l.count+=1,r.set(d,l)}return[...r.values()].sort((e,t)=>Ke(e.domains[0],t.domains[0])||Ke(e.name,t.name)||Ke(e.sid,t.sid))}function _r(i){let r=i.next_cursor;return{hits:rr(i.hits),next:i.has_more===!0&&typeof r=="number"?r:null}}var Sr=i=>/^[\w./<>-]+$/.test(i)?i:`'${i.replaceAll("'","'\\''")}'`;function Er(i,r,e){let t=i.infoarea?"--infoarea":"--package";return`erpl-adt catalog build --sid ${Sr(r||"<SID>")} ${t} ${Sr(i.name)} --format ${e}`}var Oi=500,M=class extends g{constructor(){super(...arguments);this.error="";this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let t=[],s;do{let n=_r(await e.callTool("catalog_search",{query:"",max_results:Oi,cursor:s}));t.push(...n.hits),s=n.next??void 0}while(s!==void 0&&e===this.transport);e===this.transport&&(this.scopes=Tr(t))}catch(t){e===this.transport&&(this.error=t instanceof Error?t.message:String(t))}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,t){let s=new Set(e.map(n=>n.sid)).size>1;return a`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${e.map(n=>a`<label class="scope">
            <input
              type="radio"
              name="scope"
              .value=${n.key}
              .checked=${n.key===t.key}
              @change=${()=>{this.selected=n.key,this.copied="no"}}
            />
            <span class="name mono">${n.name}</span>
            <span class="meta">${n.infoarea?"InfoArea":"Package"}</span>
            <span class="meta">${n.domains.join(", ")}</span>
            <span class="meta">${n.count} ${n.count===1?"object":"objects"}</span>
            ${s?a`<span class="meta mono">${n.sid}</span>`:c}
          </label>`)}
      </div>
    </section>`}renderFormats(){return a`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${Ar.map(e=>a`<label class="tile">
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
    </section>`}renderCommand(e){let t=e.sid||this.typedSid,s=Er(e,t,this.format),n=this.format==="openmetadata"&&!e.domains.some(o=>o==="DDIC"||o==="CDS");return a`<section>
      <erpl-section-label text="Command"></erpl-section-label>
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
              @input=${o=>{let d=o.target;this.typedSid=d.value.trim().toUpperCase(),this.copied="no"}}
            />
          </div>`}
      <div class="command">
        <code class="mono">${s}</code>
        <button type="button" ?disabled=${!t} @click=${()=>this.copy(s)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:c}
      ${n?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:c}
      <p class="note meta">
        Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let e=this.scopes,t=e?.find(s=>s.key===this.selected)??e?.[0];return a`
      <erpl-page-header title="Export" subtitle="Build a fresh feed from SAP with the command line"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${e&&t?[this.renderScopes(e,t),this.renderFormats(),this.renderCommand(t)]:c}
      ${e&&!t?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:c}
      ${this.transport&&!e&&!this.error?a`<p class="meta">Loading…</p>`:c}
    `}};M.styles=[$,z,y`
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
    `],p([C({context:k,subscribe:!0}),h({attribute:!1})],M.prototype,"transport",2),p([f()],M.prototype,"scopes",2),p([f()],M.prototype,"error",2),p([f()],M.prototype,"selected",2),p([f()],M.prototype,"format",2),p([f()],M.prototype,"typedSid",2),p([f()],M.prototype,"copied",2),M=p([x("erpl-feed-export")],M);var be=(i,r,e=!1)=>r?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${i}</span>`:a`<span class=${e?"mono":""}>${i}</span>`;function gt(i,r){return r==="from"?{id:i.fromId,name:i.fromTechnicalName,type:i.fromObjectType,label:i.fromDisplayName}:{id:i.toId,name:i.toTechnicalName,type:i.toObjectType,label:i.toDisplayName}}var Pr=(i,r)=>i.resolution!==""&&i.resolution!=="resolved"||gt(i,r).name===null;function Nr(i,r,e,t,s){let n=gt(i,r);return{id:i.id,cells:[be(n.name??n.id,e,n.name!==null),be(n.type??"",e),be(n.name===null?"Not in the catalog":n.label??"",e),be(t,e)],...n.name===null?{}:{onClick:()=>s(n.id)}}}function Dr(i,r){return{header:["Name","Type","Description","Relationship"],columns:[3,1,4,2],rows:[...i].sort((e,t)=>Se(e.edge)-Se(t.edge)).map(({edge:e,side:t})=>{let s=Pr(e,t),n=e.resolution!==""&&e.resolution!=="resolved"?` · ${e.resolution}`:"";return Nr(e,t,s,`${He(e.kind)}${n}`,r)})}}function vt(i,r,e,t){let s=d=>gt(d,r).id,n=new Map,o=new Set;for(let d of i){let l=n.get(s(d));(!l||(d.depth??0)<(l.depth??0))&&n.set(s(d),d),Pr(d,r)||o.add(s(d))}return[...n.values()].sort((d,l)=>(d.depth??0)-(l.depth??0)).map(d=>({...Nr(d,r,!o.has(s(d)),e(d.depth??0),t),id:`${r} ${s(d)}`}))}var Lr=i=>({header:["Name","Type","Description","Hops"],columns:[3,1,4,2],rows:i});function Or(i,r){return Lr(vt(i,"to",String,r))}function Mr(i,r,e){return Lr([...vt(i,"from",t=>`${t} up`,e),...vt(r,"to",t=>`${t} down`,e)])}function Ir(i){return{header:["Field","Formula"],columns:[1,3],rows:i.map(r=>({id:r.name,cells:[be(r.name,!1,!0),be(r.formula,!1,!0)]}))}}var bt={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},lineage:{label:"Lineage",empty:"No data flow is recorded for this entity"},drivers:{label:"Drivers",empty:"No calculated fields"}},yt=i=>i.out!==null||i.in!==null,Mi={graph:"Graph",table:"Table"},jr=i=>i instanceof Error?i.message:String(i),T=class extends g{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.view="";this.direction="both";this.depth=5;this.failure="";this.moreFailure="";this.loadingMore=!1;this.headerRequest=0;this.request=0}get current(){return W.includes(this.lens)?this.lens:"used-by"}get isFlow(){return this.current==="downstream"||this.current==="lineage"}get shownAs(){return this.view==="table"?"table":"graph"}willUpdate(e){let t=e.has("entityId")||e.has("transport");t&&this.loadEntity(),(t||["lens","direction","depth"].some(s=>e.has(s)))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let t=await this.transport.getEntity(this.entityId);e===this.headerRequest&&(this.entity=t)}catch{}}async fetch(e,t){let s=this.entityId;switch(t){case"used-by":case"depends-on":return{lens:t,...await this.page(e,t)};case"downstream":return{lens:t,lineage:await e.lineage(s,{maxDepth:this.depth})};case"lineage":{let n=l=>this.direction==="both"||this.direction===l?e.lineage(s,{maxDepth:this.depth,...l==="up"&&{direction:l}}):Promise.resolve(null),[o,d]=await Promise.all([n("up"),n("down")]);return{lens:t,up:o,down:d}}case"drivers":return{lens:t,fields:await e.driverTree(s)}}}async page(e,t,s){let n=this.entityId,o={edges:[],hasMore:!1,nextCursor:null},d=(v,m)=>m===null?Promise.resolve(o):v(m),l=s,u=[];do{let[v,m]=await Promise.all([d(b=>e.edgesFrom(n,b===void 0?{}:{cursor:b}),l?.out),d(b=>e.whereUsed(n,b===void 0?{}:{cursor:b}),l?.in)]);l={out:v.nextCursor,in:m.nextCursor},u=ze(t,v.edges,m.edges)}while(!u.length&&yt(l));return{neighbors:u,next:l}}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,!(!this.transport||!this.entityId))try{let t=await this.fetch(this.transport,this.current);e===this.request&&(this.data=t)}catch(t){e===this.request&&(this.failure=jr(t))}}async loadMore(){let e=this.data;if(!this.transport||!e||!("neighbors"in e)||!yt(e.next)||this.loadingMore)return;let t=this.request;this.loadingMore=!0,this.moreFailure="";try{let s=await this.page(this.transport,e.lens,e.next);if(t!==this.request)return;this.data={lens:e.lens,neighbors:[...e.neighbors,...s.neighbors],next:s.next}}catch(s){t===this.request&&(this.moreFailure=jr(s))}t===this.request&&(this.loadingMore=!1)}show(e,t=this.view){this.lens=e,this.view=t,N(this,{name:"relate",id:this.entityId,lens:e,...t&&{view:t}})}async onViewKey(e){e.key!=="ArrowRight"&&e.key!=="ArrowLeft"||(e.preventDefault(),e.stopPropagation(),this.show(this.current,this.shownAs==="graph"?"table":"graph"),await this.updateComplete,this.renderRoot.querySelector('.views [aria-selected="true"]')?.focus())}async onTabKey(e){let t=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!t)return;e.preventDefault();let s=W[(W.indexOf(this.current)+t+W.length)%W.length];this.show(s),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return c;let t={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${A(t)} @click=${s=>_(this,s,t)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){let t=s=>N(this,{name:"entity",id:s});switch(e.lens){case"used-by":case"depends-on":return Dr(e.neighbors,t);case"downstream":return Or(e.lineage.chain,t);case"lineage":return Mr(e.up?.chain??[],e.down?.chain??[],t);case"drivers":return Ir(e.fields)}}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:c;let t=this.table(e);return a`
      ${Be(e.lens,a`<erpl-divided-table .header=${t.header} .columns=${t.columns} .rows=${t.rows}
          empty-text=${bt[e.lens].empty}></erpl-divided-table>`)}
      ${e.lens==="downstream"&&e.lineage.truncated||e.lens==="lineage"&&(e.up?.truncated||e.down?.truncated)?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:c}
      ${"neighbors"in e&&yt(e.next)?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:c}
          </div>`:c}
    `}renderViews(){return this.isFlow?a`<div class="views" role="tablist" aria-label="View" @keydown=${this.onViewKey}>
      ${at.map(e=>a`<button role="tab" aria-selected=${String(e===this.shownAs)}
          tabindex=${e===this.shownAs?"0":"-1"} @click=${()=>this.show(this.current,e)}>
          ${Mi[e]}</button>`)}
    </div>`:c}renderPanel(){return!this.isFlow||this.shownAs==="table"?this.renderLens():a`<erpl-lineage-graph entity-id=${this.entityId} depth=${this.depth}
      direction=${this.current==="downstream"?"down":this.direction} .transport=${this.transport}>
      <div slot="fallback">${this.renderLens()}</div>
    </erpl-lineage-graph>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar">
        <div role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
          ${W.map(t=>a`<button role="tab" aria-selected=${String(t===e)}
              tabindex=${t===e?"0":"-1"} @click=${()=>this.show(t)}>${bt[t].label}</button>`)}
        </div>
        ${this.renderViews()}
      </div>
      <div role="tabpanel" aria-label=${bt[e].label}>${this.renderPanel()}</div>
    `}};T.styles=[$,y`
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
    `],p([h({attribute:"entity-id"})],T.prototype,"entityId",2),p([h()],T.prototype,"lens",2),p([h()],T.prototype,"view",2),p([h()],T.prototype,"direction",2),p([h({type:Number})],T.prototype,"depth",2),p([C({context:k,subscribe:!0}),h({attribute:!1})],T.prototype,"transport",2),p([f()],T.prototype,"entity",2),p([f()],T.prototype,"data",2),p([f()],T.prototype,"failure",2),p([f()],T.prototype,"moreFailure",2),p([f()],T.prototype,"loadingMore",2),T=p([x("erpl-relationships")],T);var qr=i=>i.slice(0,16);function Ii(i){let[r,e,t]=i.slice(0,10).split("-").map(Number);return!r||!e||!t?qr(i):`${Fe(new Date(r,e-1,t),new Date)} ${i.slice(11,16)}`}function Ur(i,r){if(i==="ok"||i==="")return c;let e=i.charAt(0).toUpperCase()+i.slice(1);return a`<erpl-pill slot=${r??c} kind="warning">${e}</erpl-pill>`}var Br=i=>i.finishedAt||i.startedAt,X=class extends g{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[t,s]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:t,runs:s})}catch(t){e===this.transport&&(this.error=t instanceof Error?t.message:String(t))}}renderStrip(e){let t=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${t.map(([s,n,o])=>a`<div class="stat">
          <div class="caps">${s.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${n}</div>
        </div>`)}
    </div>`}renderRuns(e){let t=e.map(s=>({id:s.id,cells:[a`<span class="mono">${qr(Br(s))}</span>`,s.scope,a`<span class="muted">${s.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${ir(s)}</span>${Ur(s.status)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[2,3,2,4]}
        .rows=${t}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${Ii(Br(e))} · ${e.scope}`:""}>
        ${e?Ur(e.status,"pill"):c}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:c}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:c}
    `}};X.styles=[$,z,y`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([C({context:k,subscribe:!0}),h({attribute:!1})],X.prototype,"transport",2),p([f()],X.prototype,"data",2),p([f()],X.prototype,"error",2),X=p([x("erpl-sync-status")],X);var le=class extends g{constructor(){super();this.route={name:"discover"};this.addEventListener(lt,e=>{e.stopPropagation(),this.router?.navigate(e.detail.route)})}connectedCallback(){super.connectedCallback(),this.router=new je,this.route=this.router.route,this.router.subscribe(e=>this.route=e)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <main class=${e?"flush":""}>${this.view(this.route)}</main>`}view(e){switch(e.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${e.name==="entity"?e.id:""}
          domain=${e.name==="discover"&&e.domain||c}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${e.id} lens=${e.lens??"used-by"}
          view=${e.view??""}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${e.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export></erpl-feed-export>`}}};le.styles=[$,y`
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
    `],p([nt({context:k}),h({attribute:!1})],le.prototype,"transport",2),p([f()],le.prototype,"route",2),le=p([x("erpl-app-shell")],le);
