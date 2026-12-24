var Ar=Object.defineProperty;var Tr=Object.getOwnPropertyDescriptor;var d=(e,r,t,n)=>{for(var s=n>1?void 0:n?Tr(r,t):r,i=e.length-1,o;i>=0;i--)(o=e[i])&&(s=(n?o(r,t,s):o(s))||s);return n&&s&&Ar(r,t,s),s};var St=globalThis,Rt=St.ShadowRoot&&(St.ShadyCSS===void 0||St.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,Yt=Symbol(),ve=new WeakMap,$t=class{constructor(r,t,n){if(this._$cssResult$=!0,n!==Yt)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=r,this.t=t}get styleSheet(){let r=this.o,t=this.t;if(Rt&&r===void 0){let n=t!==void 0&&t.length===1;n&&(r=ve.get(t)),r===void 0&&((this.o=r=new CSSStyleSheet).replaceSync(this.cssText),n&&ve.set(t,r))}return r}toString(){return this.cssText}},be=e=>new $t(typeof e=="string"?e:e+"",void 0,Yt),x=(e,...r)=>{let t=e.length===1?e[0]:r.reduce((n,s,i)=>n+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(s)+e[i+1],e[0]);return new $t(t,e,Yt)},ye=(e,r)=>{if(Rt)e.adoptedStyleSheets=r.map(t=>t instanceof CSSStyleSheet?t:t.styleSheet);else for(let t of r){let n=document.createElement("style"),s=St.litNonce;s!==void 0&&n.setAttribute("nonce",s),n.textContent=t.cssText,e.appendChild(n)}},Gt=Rt?e=>e:e=>e instanceof CSSStyleSheet?(r=>{let t="";for(let n of r.cssRules)t+=n.cssText;return be(t)})(e):e;var{is:Sr,defineProperty:Rr,getOwnPropertyDescriptor:Or,getOwnPropertyNames:Er,getOwnPropertySymbols:jr,getPrototypeOf:Pr}=Object,Ot=globalThis,xe=Ot.trustedTypes,Nr=xe?xe.emptyScript:"",Mr=Ot.reactiveElementPolyfillSupport,wt=(e,r)=>e,_t={toAttribute(e,r){switch(r){case Boolean:e=e?Nr:null;break;case Object:case Array:e=e==null?e:JSON.stringify(e)}return e},fromAttribute(e,r){let t=e;switch(r){case Boolean:t=e!==null;break;case Number:t=e===null?null:Number(e);break;case Object:case Array:try{t=JSON.parse(e)}catch{t=null}}return t}},Et=(e,r)=>!Sr(e,r),$e={attribute:!0,type:String,converter:_t,reflect:!1,useDefault:!1,hasChanged:Et};Symbol.metadata??=Symbol("metadata"),Ot.litPropertyMetadata??=new WeakMap;var J=class extends HTMLElement{static addInitializer(r){this._$Ei(),(this.l??=[]).push(r)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(r,t=$e){if(t.state&&(t.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(r)&&((t=Object.create(t)).wrapped=!0),this.elementProperties.set(r,t),!t.noAccessor){let n=Symbol(),s=this.getPropertyDescriptor(r,n,t);s!==void 0&&Rr(this.prototype,r,s)}}static getPropertyDescriptor(r,t,n){let{get:s,set:i}=Or(this.prototype,r)??{get(){return this[t]},set(o){this[t]=o}};return{get:s,set(o){let c=s?.call(this);i?.call(this,o),this.requestUpdate(r,c,n)},configurable:!0,enumerable:!0}}static getPropertyOptions(r){return this.elementProperties.get(r)??$e}static _$Ei(){if(this.hasOwnProperty(wt("elementProperties")))return;let r=Pr(this);r.finalize(),r.l!==void 0&&(this.l=[...r.l]),this.elementProperties=new Map(r.elementProperties)}static finalize(){if(this.hasOwnProperty(wt("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(wt("properties"))){let t=this.properties,n=[...Er(t),...jr(t)];for(let s of n)this.createProperty(s,t[s])}let r=this[Symbol.metadata];if(r!==null){let t=litPropertyMetadata.get(r);if(t!==void 0)for(let[n,s]of t)this.elementProperties.set(n,s)}this._$Eh=new Map;for(let[t,n]of this.elementProperties){let s=this._$Eu(t,n);s!==void 0&&this._$Eh.set(s,t)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(r){let t=[];if(Array.isArray(r)){let n=new Set(r.flat(1/0).reverse());for(let s of n)t.unshift(Gt(s))}else r!==void 0&&t.push(Gt(r));return t}static _$Eu(r,t){let n=t.attribute;return n===!1?void 0:typeof n=="string"?n:typeof r=="string"?r.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(r=>this.enableUpdating=r),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(r=>r(this))}addController(r){(this._$EO??=new Set).add(r),this.renderRoot!==void 0&&this.isConnected&&r.hostConnected?.()}removeController(r){this._$EO?.delete(r)}_$E_(){let r=new Map,t=this.constructor.elementProperties;for(let n of t.keys())this.hasOwnProperty(n)&&(r.set(n,this[n]),delete this[n]);r.size>0&&(this._$Ep=r)}createRenderRoot(){let r=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return ye(r,this.constructor.elementStyles),r}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(r=>r.hostConnected?.())}enableUpdating(r){}disconnectedCallback(){this._$EO?.forEach(r=>r.hostDisconnected?.())}attributeChangedCallback(r,t,n){this._$AK(r,n)}_$ET(r,t){let n=this.constructor.elementProperties.get(r),s=this.constructor._$Eu(r,n);if(s!==void 0&&n.reflect===!0){let i=(n.converter?.toAttribute!==void 0?n.converter:_t).toAttribute(t,n.type);this._$Em=r,i==null?this.removeAttribute(s):this.setAttribute(s,i),this._$Em=null}}_$AK(r,t){let n=this.constructor,s=n._$Eh.get(r);if(s!==void 0&&this._$Em!==s){let i=n.getPropertyOptions(s),o=typeof i.converter=="function"?{fromAttribute:i.converter}:i.converter?.fromAttribute!==void 0?i.converter:_t;this._$Em=s;let c=o.fromAttribute(t,i.type);this[s]=c??this._$Ej?.get(s)??c,this._$Em=null}}requestUpdate(r,t,n,s=!1,i){if(r!==void 0){let o=this.constructor;if(s===!1&&(i=this[r]),n??=o.getPropertyOptions(r),!((n.hasChanged??Et)(i,t)||n.useDefault&&n.reflect&&i===this._$Ej?.get(r)&&!this.hasAttribute(o._$Eu(r,n))))return;this.C(r,t,n)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(r,t,{useDefault:n,reflect:s,wrapped:i},o){n&&!(this._$Ej??=new Map).has(r)&&(this._$Ej.set(r,o??t??this[r]),i!==!0||o!==void 0)||(this._$AL.has(r)||(this.hasUpdated||n||(t=void 0),this._$AL.set(r,t)),s===!0&&this._$Em!==r&&(this._$Eq??=new Set).add(r))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(t){Promise.reject(t)}let r=this.scheduleUpdate();return r!=null&&await r,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[s,i]of this._$Ep)this[s]=i;this._$Ep=void 0}let n=this.constructor.elementProperties;if(n.size>0)for(let[s,i]of n){let{wrapped:o}=i,c=this[s];o!==!0||this._$AL.has(s)||c===void 0||this.C(s,void 0,i,c)}}let r=!1,t=this._$AL;try{r=this.shouldUpdate(t),r?(this.willUpdate(t),this._$EO?.forEach(n=>n.hostUpdate?.()),this.update(t)):this._$EM()}catch(n){throw r=!1,this._$EM(),n}r&&this._$AE(t)}willUpdate(r){}_$AE(r){this._$EO?.forEach(t=>t.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(r)),this.updated(r)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(r){return!0}update(r){this._$Eq&&=this._$Eq.forEach(t=>this._$ET(t,this[t])),this._$EM()}updated(r){}firstUpdated(r){}};J.elementStyles=[],J.shadowRootOptions={mode:"open"},J[wt("elementProperties")]=new Map,J[wt("finalized")]=new Map,Mr?.({ReactiveElement:J}),(Ot.reactiveElementVersions??=[]).push("2.1.2");var Xt=globalThis,we=e=>e,jt=Xt.trustedTypes,_e=jt?jt.createPolicy("lit-html",{createHTML:e=>e}):void 0,Zt="$lit$",F=`lit$${Math.random().toFixed(9).slice(2)}$`,te="?"+F,Dr=`<${te}>`,ot=document,kt=()=>ot.createComment(""),At=e=>e===null||typeof e!="object"&&typeof e!="function",ee=Array.isArray,Re=e=>ee(e)||typeof e?.[Symbol.iterator]=="function",Qt=`[ 	
\f\r]`,Ct=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,Ce=/-->/g,ke=/>/g,st=RegExp(`>|${Qt}(?:([^\\s"'>=/]+)(${Qt}*=${Qt}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),Ae=/'/g,Te=/"/g,Oe=/^(?:script|style|textarea|title)$/i,re=e=>(r,...t)=>({_$litType$:e,strings:r,values:t}),a=re(1),ne=re(2),Sn=re(3),N=Symbol.for("lit-noChange"),p=Symbol.for("lit-nothing"),Se=new WeakMap,it=ot.createTreeWalker(ot,129);function Ee(e,r){if(!ee(e)||!e.hasOwnProperty("raw"))throw Error("invalid template strings array");return _e!==void 0?_e.createHTML(r):r}var je=(e,r)=>{let t=e.length-1,n=[],s,i=r===2?"<svg>":r===3?"<math>":"",o=Ct;for(let c=0;c<t;c++){let l=e[c],g,C,h=-1,y=0;for(;y<l.length&&(o.lastIndex=y,C=o.exec(l),C!==null);)y=o.lastIndex,o===Ct?C[1]==="!--"?o=Ce:C[1]!==void 0?o=ke:C[2]!==void 0?(Oe.test(C[2])&&(s=RegExp("</"+C[2],"g")),o=st):C[3]!==void 0&&(o=st):o===st?C[0]===">"?(o=s??Ct,h=-1):C[1]===void 0?h=-2:(h=o.lastIndex-C[2].length,g=C[1],o=C[3]===void 0?st:C[3]==='"'?Te:Ae):o===Te||o===Ae?o=st:o===Ce||o===ke?o=Ct:(o=st,s=void 0);let _=o===st&&e[c+1].startsWith("/>")?" ":"";i+=o===Ct?l+Dr:h>=0?(n.push(g),l.slice(0,h)+Zt+l.slice(h)+F+_):l+F+(h===-2?c:_)}return[Ee(e,i+(e[t]||"<?>")+(r===2?"</svg>":r===3?"</math>":"")),n]},Tt=class e{constructor({strings:r,_$litType$:t},n){let s;this.parts=[];let i=0,o=0,c=r.length-1,l=this.parts,[g,C]=je(r,t);if(this.el=e.createElement(g,n),it.currentNode=this.el.content,t===2||t===3){let h=this.el.content.firstChild;h.replaceWith(...h.childNodes)}for(;(s=it.nextNode())!==null&&l.length<c;){if(s.nodeType===1){if(s.hasAttributes())for(let h of s.getAttributeNames())if(h.endsWith(Zt)){let y=C[o++],_=s.getAttribute(h).split(F),T=/([.?@])?(.*)/.exec(y);l.push({type:1,index:i,name:T[2],strings:_,ctor:T[1]==="."?Nt:T[1]==="?"?Mt:T[1]==="@"?Dt:lt}),s.removeAttribute(h)}else h.startsWith(F)&&(l.push({type:6,index:i}),s.removeAttribute(h));if(Oe.test(s.tagName)){let h=s.textContent.split(F),y=h.length-1;if(y>0){s.textContent=jt?jt.emptyScript:"";for(let _=0;_<y;_++)s.append(h[_],kt()),it.nextNode(),l.push({type:2,index:++i});s.append(h[y],kt())}}}else if(s.nodeType===8)if(s.data===te)l.push({type:2,index:i});else{let h=-1;for(;(h=s.data.indexOf(F,h+1))!==-1;)l.push({type:7,index:i}),h+=F.length-1}i++}}static createElement(r,t){let n=ot.createElement("template");return n.innerHTML=r,n}};function at(e,r,t=e,n){if(r===N)return r;let s=n!==void 0?t._$Co?.[n]:t._$Cl,i=At(r)?void 0:r._$litDirective$;return s?.constructor!==i&&(s?._$AO?.(!1),i===void 0?s=void 0:(s=new i(e),s._$AT(e,t,n)),n!==void 0?(t._$Co??=[])[n]=s:t._$Cl=s),s!==void 0&&(r=at(e,s._$AS(e,r.values),s,n)),r}var Pt=class{constructor(r,t){this._$AV=[],this._$AN=void 0,this._$AD=r,this._$AM=t}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(r){let{el:{content:t},parts:n}=this._$AD,s=(r?.creationScope??ot).importNode(t,!0);it.currentNode=s;let i=it.nextNode(),o=0,c=0,l=n[0];for(;l!==void 0;){if(o===l.index){let g;l.type===2?g=new mt(i,i.nextSibling,this,r):l.type===1?g=new l.ctor(i,l.name,l.strings,this,r):l.type===6&&(g=new It(i,this,r)),this._$AV.push(g),l=n[++c]}o!==l?.index&&(i=it.nextNode(),o++)}return it.currentNode=ot,s}p(r){let t=0;for(let n of this._$AV)n!==void 0&&(n.strings!==void 0?(n._$AI(r,n,t),t+=n.strings.length-2):n._$AI(r[t])),t++}},mt=class e{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(r,t,n,s){this.type=2,this._$AH=p,this._$AN=void 0,this._$AA=r,this._$AB=t,this._$AM=n,this.options=s,this._$Cv=s?.isConnected??!0}get parentNode(){let r=this._$AA.parentNode,t=this._$AM;return t!==void 0&&r?.nodeType===11&&(r=t.parentNode),r}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(r,t=this){r=at(this,r,t),At(r)?r===p||r==null||r===""?(this._$AH!==p&&this._$AR(),this._$AH=p):r!==this._$AH&&r!==N&&this._(r):r._$litType$!==void 0?this.$(r):r.nodeType!==void 0?this.T(r):Re(r)?this.k(r):this._(r)}O(r){return this._$AA.parentNode.insertBefore(r,this._$AB)}T(r){this._$AH!==r&&(this._$AR(),this._$AH=this.O(r))}_(r){this._$AH!==p&&At(this._$AH)?this._$AA.nextSibling.data=r:this.T(ot.createTextNode(r)),this._$AH=r}$(r){let{values:t,_$litType$:n}=r,s=typeof n=="number"?this._$AC(r):(n.el===void 0&&(n.el=Tt.createElement(Ee(n.h,n.h[0]),this.options)),n);if(this._$AH?._$AD===s)this._$AH.p(t);else{let i=new Pt(s,this),o=i.u(this.options);i.p(t),this.T(o),this._$AH=i}}_$AC(r){let t=Se.get(r.strings);return t===void 0&&Se.set(r.strings,t=new Tt(r)),t}k(r){ee(this._$AH)||(this._$AH=[],this._$AR());let t=this._$AH,n,s=0;for(let i of r)s===t.length?t.push(n=new e(this.O(kt()),this.O(kt()),this,this.options)):n=t[s],n._$AI(i),s++;s<t.length&&(this._$AR(n&&n._$AB.nextSibling,s),t.length=s)}_$AR(r=this._$AA.nextSibling,t){for(this._$AP?.(!1,!0,t);r!==this._$AB;){let n=we(r).nextSibling;we(r).remove(),r=n}}setConnected(r){this._$AM===void 0&&(this._$Cv=r,this._$AP?.(r))}},lt=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(r,t,n,s,i){this.type=1,this._$AH=p,this._$AN=void 0,this.element=r,this.name=t,this._$AM=s,this.options=i,n.length>2||n[0]!==""||n[1]!==""?(this._$AH=Array(n.length-1).fill(new String),this.strings=n):this._$AH=p}_$AI(r,t=this,n,s){let i=this.strings,o=!1;if(i===void 0)r=at(this,r,t,0),o=!At(r)||r!==this._$AH&&r!==N,o&&(this._$AH=r);else{let c=r,l,g;for(r=i[0],l=0;l<i.length-1;l++)g=at(this,c[n+l],t,l),g===N&&(g=this._$AH[l]),o||=!At(g)||g!==this._$AH[l],g===p?r=p:r!==p&&(r+=(g??"")+i[l+1]),this._$AH[l]=g}o&&!s&&this.j(r)}j(r){r===p?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,r??"")}},Nt=class extends lt{constructor(){super(...arguments),this.type=3}j(r){this.element[this.name]=r===p?void 0:r}},Mt=class extends lt{constructor(){super(...arguments),this.type=4}j(r){this.element.toggleAttribute(this.name,!!r&&r!==p)}},Dt=class extends lt{constructor(r,t,n,s,i){super(r,t,n,s,i),this.type=5}_$AI(r,t=this){if((r=at(this,r,t,0)??p)===N)return;let n=this._$AH,s=r===p&&n!==p||r.capture!==n.capture||r.once!==n.once||r.passive!==n.passive,i=r!==p&&(n===p||s);s&&this.element.removeEventListener(this.name,this,n),i&&this.element.addEventListener(this.name,this,r),this._$AH=r}handleEvent(r){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,r):this._$AH.handleEvent(r)}},It=class{constructor(r,t,n){this.element=r,this.type=6,this._$AN=void 0,this._$AM=t,this.options=n}get _$AU(){return this._$AM._$AU}_$AI(r){at(this,r)}},Pe={M:Zt,P:F,A:te,C:1,L:je,R:Pt,D:Re,V:at,I:mt,H:lt,N:Mt,U:Dt,B:Nt,F:It},Ir=Xt.litHtmlPolyfillSupport;Ir?.(Tt,mt),(Xt.litHtmlVersions??=[]).push("3.3.3");var Ne=(e,r,t)=>{let n=t?.renderBefore??r,s=n._$litPart$;if(s===void 0){let i=t?.renderBefore??null;n._$litPart$=s=new mt(r.insertBefore(kt(),i),i,void 0,t??{})}return s._$AI(e),s};var se=globalThis,b=class extends J{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let r=super.createRenderRoot();return this.renderOptions.renderBefore??=r.firstChild,r}update(r){let t=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(r),this._$Do=Ne(t,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return N}};b._$litElement$=!0,b.finalized=!0,se.litElementHydrateSupport?.({LitElement:b});var Lr=se.litElementPolyfillSupport;Lr?.({LitElement:b});(se.litElementVersions??=[]).push("4.2.2");var $=e=>(r,t)=>{t!==void 0?t.addInitializer(()=>{customElements.define(e,r)}):customElements.define(e,r)};var Br={attribute:!0,type:String,converter:_t,reflect:!1,hasChanged:Et},Ur=(e=Br,r,t)=>{let{kind:n,metadata:s}=t,i=globalThis.litPropertyMetadata.get(s);if(i===void 0&&globalThis.litPropertyMetadata.set(s,i=new Map),n==="setter"&&((e=Object.create(e)).wrapped=!0),i.set(t.name,e),n==="accessor"){let{name:o}=t;return{set(c){let l=r.get.call(this);r.set.call(this,c),this.requestUpdate(o,l,e,!0,c)},init(c){return c!==void 0&&this.C(o,void 0,e,c),c}}}if(n==="setter"){let{name:o}=t;return function(c){let l=this[o];r.call(this,c),this.requestUpdate(o,l,e,!0,c)}}throw Error("Unsupported decorator location: "+n)};function f(e){return(r,t)=>typeof t=="object"?Ur(e,r,t):((n,s,i)=>{let o=s.hasOwnProperty(i);return s.constructor.createProperty(i,n),o?Object.getOwnPropertyDescriptor(s,i):void 0})(e,r,t)}function v(e){return f({...e,state:!0,attribute:!1})}var ct=(e,r,t)=>(t.configurable=!0,t.enumerable=!0,Reflect.decorate&&typeof r!="object"&&Object.defineProperty(e,r,t),t);function Me(e,r){return(t,n,s)=>{let i=o=>o.renderRoot?.querySelector(e)??null;if(r){let{get:o,set:c}=typeof n=="object"?t:s??(()=>{let l=Symbol();return{get(){return this[l]},set(g){this[l]=g}}})();return ct(t,n,{get(){let l=o.call(this);return l===void 0&&(l=i(this),(l!==null||this.hasUpdated)&&c.call(this,l)),l}})}return ct(t,n,{get(){return i(this)}})}}var w=x`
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
`,G=x`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var pt=class extends b{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};pt.styles=[w,G,x`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],d([f()],pt.prototype,"text",2),d([f({type:Boolean,reflect:!0,attribute:"on-sidebar"})],pt.prototype,"onSidebar",2),pt=d([$("erpl-section-label")],pt);var Q=class extends Event{constructor(r,t,n,s){super("context-request",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=t,this.callback=n,this.subscribe=s??!1}};var ht=class{constructor(r,t,n,s){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(i,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=i,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(i,o)),this.unsubscribe=o},this.host=r,t.context!==void 0){let i=t;this.context=i.context,this.callback=i.callback,this.subscribe=i.subscribe??!1}else this.context=t,this.callback=n,this.subscribe=s??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new Q(this.context,this.host,this.t,this.subscribe))}};var Lt=class{get value(){return this.o}set value(r){this.setValue(r)}setValue(r,t=!1){let n=t||!Object.is(r,this.o);this.o=r,n&&this.updateObservers()}constructor(r){this.subscriptions=new Map,this.updateObservers=()=>{for(let[t,{disposer:n}]of this.subscriptions)t(this.o,n)},r!==void 0&&(this.value=r)}addCallback(r,t,n){if(!n)return void r(this.value);this.subscriptions.has(r)||this.subscriptions.set(r,{disposer:()=>{this.subscriptions.delete(r)},consumerHost:t});let{disposer:s}=this.subscriptions.get(r);r(this.value,s)}clearCallbacks(){this.subscriptions.clear()}};var ie=class extends Event{constructor(r,t){super("context-provider",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=t}},gt=class extends Lt{constructor(r,t,n){super(t.context!==void 0?t.initialValue:n),this.onContextRequest=s=>{if(s.context!==this.context)return;let i=s.contextTarget??s.composedPath()[0];i!==this.host&&(s.stopPropagation(),this.addCallback(s.callback,i,s.subscribe))},this.onProviderRequest=s=>{if(s.context!==this.context||(s.contextTarget??s.composedPath()[0])===this.host)return;let i=new Set;for(let[o,{consumerHost:c}]of this.subscriptions)i.has(o)||(i.add(o),c.dispatchEvent(new Q(this.context,c,o,!0)));s.stopPropagation()},this.host=r,t.context!==void 0?this.context=t.context:this.context=t,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new ie(this.context,this.host))}};function oe({context:e}){return(r,t)=>{let n=new WeakMap;if(typeof t=="object")return{get(){return r.get.call(this)},set(s){return n.get(this).setValue(s),r.set.call(this,s)},init(s){return n.set(this,new gt(this,{context:e,initialValue:s})),s}};{r.constructor.addInitializer((o=>{n.set(o,new gt(o,{context:e}))}));let s=Object.getOwnPropertyDescriptor(r,t),i;if(s===void 0){let o=new WeakMap;i={get(){return o.get(this)},set(c){n.get(this).setValue(c),o.set(this,c)},configurable:!0,enumerable:!0}}else{let o=s.set;i={...s,set(c){n.get(this).setValue(c),o?.call(this,c)}}}return void Object.defineProperty(r,t,i)}}}function S({context:e,subscribe:r}){return(t,n)=>{typeof n=="object"?n.addInitializer((function(){new ht(this,{context:e,callback:s=>{t.set.call(this,s)},subscribe:r})})):t.constructor.addInitializer((s=>{new ht(s,{context:e,callback:i=>{s[n]=i},subscribe:r})}))}}var zr=["used-by","depends-on","downstream","drivers"],ae={name:"discover"};function qr(e){let[r="",t=""]=e.split("?",2),n=new URLSearchParams(t),s;try{s=r.split("/").filter(Boolean).map(decodeURIComponent)}catch{return ae}let[i,o,c]=s;if(s.length===0){let l=n.get("domain");return l?{name:"discover",domain:l}:ae}if(i==="admin"&&s.length===2&&(o==="sync"||o==="feed"))return{name:o};if(i==="curate"&&o&&s.length===2)return{name:"curate",id:o};if(i==="entity"&&o&&s.length===2)return{name:"entity",id:o};if(i==="entity"&&o&&s.length===3&&c==="relate"){let l=zr.find(g=>g===n.get("lens"));return l?{name:"relate",id:o,lens:l}:{name:"relate",id:o}}return ae}function B(e){switch(e.name){case"discover":return e.domain?`/?${new URLSearchParams({domain:e.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(e.id)}`;case"relate":return`/entity/${encodeURIComponent(e.id)}/relate${e.lens?`?lens=${e.lens}`:""}`;case"curate":return`/curate/${encodeURIComponent(e.id)}`;case"sync":return"/admin/sync";case"feed":return"/admin/feed"}}var Bt=class{constructor(r=window){this.win=r;this.listeners=new Set;this.onPopState=()=>this.show(this.address());this.current=this.address(),r.addEventListener("popstate",this.onPopState)}get route(){return this.current}navigate(r,{replace:t=!1}={}){this.win.history[t?"replaceState":"pushState"](null,"",B(r)),this.show(r)}subscribe(r){return this.listeners.add(r),()=>this.listeners.delete(r)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return qr(this.win.location.pathname+this.win.location.search)}show(r){this.current=r;for(let t of this.listeners)t(r)}};var le="erpl-navigate";function dt(e,r){e.dispatchEvent(new CustomEvent(le,{detail:{route:r},bubbles:!0,composed:!0}))}function V(e,r,t){r.button!==0||r.metaKey||r.ctrlKey||r.shiftKey||r.altKey||(r.preventDefault(),dt(e,t))}var k=Symbol.for("erpl-adt-transport");var Jr=["ABAP","DDIC","CDS","BW"],Fr=e=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${ne`<path d=${e} />`}</svg>`,ce={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},U=class extends b{constructor(){super(...arguments);this.route={name:"discover"};this.failure=""}updated(t){t.has("transport")&&this.load()}async load(){let t=this.transport;if(this.stats=void 0,this.types=void 0,this.failure="",!!t)try{let[n,s]=await Promise.all([t.stats(),t.objectTypes()]);if(t!==this.transport)return;this.stats=n,this.types=s}catch(n){if(t!==this.transport)return;this.failure=n instanceof Error?n.message:String(n)}}render(){let{route:t,stats:n}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${ne`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:ce.discover,current:t.name==="entity"||t.name==="discover"&&!t.domain,count:n?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:ce.sync,current:t.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:ce.feed,current:t.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${Jr.map(s=>{let i=this.count(s);return this.link({name:"discover",domain:s},s,{current:t.name==="discover"&&t.domain===s,count:i,empty:i===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(t){return this.types?.filter(n=>n.domain===t).reduce((n,s)=>n+s.count,0)}link(t,n,s){return a`<a
      href=${B(t)}
      class=${s.empty?"empty":""}
      aria-current=${s.current?"page":p}
      @click=${i=>V(this,i,t)}
    >
      ${s.icon?Fr(s.icon):p}
      <span class="label">${n}</span>
      ${s.count===void 0?p:a`<span class="count">${s.count}</span>`}
      ${s.extra??p}
    </a>`}alert(){let t=this.stats?.cacheLastRun?.status;if(!t||t==="ok")return p;let n=`Last sync ${t}`;return a`<span class="alert" role="img" aria-label=${n} title=${n}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return p;let{schemaVersion:t,cacheSyncedAt:n}=this.stats,s=[t?`schema v${t}`:"",n?`synced ${n.slice(11,16)}`:""].filter(Boolean);return s.length===0?p:a`<footer title=${n??p}>${s.join(" · ")}</footer>`}};U.styles=[w,x`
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
    `],d([S({context:k,subscribe:!0}),f({attribute:!1})],U.prototype,"transport",2),d([f({attribute:!1})],U.prototype,"route",2),d([v()],U.prototype,"stats",2),d([v()],U.prototype,"types",2),d([v()],U.prototype,"failure",2),U=d([$("erpl-sidebar")],U);var K={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},ft=e=>(...r)=>({_$litDirective$:e,values:r}),X=class{constructor(r){}get _$AU(){return this._$AM._$AU}_$AT(r,t,n){this._$Ct=r,this._$AM=t,this._$Ci=n}_$AS(r,t){return this.update(r,t)}update(r,t){return this.render(...t)}};var{I:Vr}=Pe,De=e=>e;var Le=e=>e.strings===void 0,Ie=()=>document.createComment(""),vt=(e,r,t)=>{let n=e._$AA.parentNode,s=r===void 0?e._$AB:r._$AA;if(t===void 0){let i=n.insertBefore(Ie(),s),o=n.insertBefore(Ie(),s);t=new Vr(i,o,e,e.options)}else{let i=t._$AB.nextSibling,o=t._$AM,c=o!==e;if(c){let l;t._$AQ?.(e),t._$AM=e,t._$AP!==void 0&&(l=e._$AU)!==o._$AU&&t._$AP(l)}if(i!==s||c){let l=t._$AA;for(;l!==i;){let g=De(l).nextSibling;De(n).insertBefore(l,s),l=g}}}return t},Z=(e,r,t=e)=>(e._$AI(r,t),e),Kr={},bt=(e,r=Kr)=>e._$AH=r,Be=e=>e._$AH,Ut=e=>{e._$AR(),e._$AA.remove()};var pe=ft(class extends X{constructor(e){if(super(e),e.type!==K.PROPERTY&&e.type!==K.ATTRIBUTE&&e.type!==K.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!Le(e))throw Error("`live` bindings can only contain a single expression")}render(e){return e}update(e,[r]){if(r===N||r===p)return r;let t=e.element,n=e.name;if(e.type===K.PROPERTY){if(r===t[n])return N}else if(e.type===K.BOOLEAN_ATTRIBUTE){if(!!r===t.hasAttribute(n))return N}else if(e.type===K.ATTRIBUTE&&t.getAttribute(n)===r+"")return N;return bt(e),r}});var tt=class extends b{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:p}
      </div>
      <slot name="actions"></slot>
    </div>`}};tt.styles=[w,x`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],d([f()],tt.prototype,"title",2),d([f()],tt.prototype,"subtitle",2),d([f({type:Boolean,reflect:!0})],tt.prototype,"entity",2),tt=d([$("erpl-page-header")],tt);var yt=class extends b{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};yt.styles=[w,x`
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
    `],d([f({reflect:!0})],yt.prototype,"kind",2),yt=d([$("erpl-pill")],yt);var de=["Public","Internal","Confidential"],Wr=["definition","owner","lob","confidentiality"],Yr=e=>de.find(r=>r.toLowerCase()===e.toLowerCase())??e,Gr=e=>({definition:e.bizDefinition??"",owner:e.bizOwner??"",lob:e.bizLob??"",confidentiality:Yr(e.bizConfidentiality??"")}),Ue=e=>e instanceof Error?e.message:String(e),D=class extends b{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error=""}willUpdate(t){(t.has("transport")||t.has("entityId"))&&this.load()}updated(){let t=this.renderRoot.querySelector("select");t&&(t.value=this.draft.confidentiality)}async load(){let{transport:t,entityId:n}=this;if(this.entity=void 0,this.saving=!1,this.error="",!t||!n)return;let s=()=>t===this.transport&&n===this.entityId;try{let i=await t.getEntity(n);if(!s())return;i&&(this.initial=this.draft=Gr(i)),this.entity=i}catch(i){s()&&(this.error=Ue(i))}}changes(){let t={};for(let n of Wr){let s=this.draft[n].trim();s!==this.initial[n].trim()&&(t[n]=s)}return t}back(){dt(this,{name:"entity",id:this.entityId})}async save(t){t.preventDefault();let{transport:n,entityId:s}=this,i=this.changes();if(!(!n||this.saving||Object.keys(i).length===0)){this.saving=!0,this.error="";try{await n.annotate(s,i),s===this.entityId&&this.back()}catch(o){s===this.entityId&&(this.error=`Save failed: ${Ue(o)}`)}finally{s===this.entityId&&(this.saving=!1)}}}edit(t){return n=>{this.draft={...this.draft,[t]:n.target.value}}}line(t,n){return a`<div>
      <label for=${t}>${n}</label>
      <input id=${t} name=${t} autocomplete="off" .value=${pe(this.draft[t])} @input=${this.edit(t)} />
    </div>`}renderSelect(){let t=this.initial.confidentiality,n=["",...de,...t&&!de.includes(t)?[t]:[]];return a`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit("confidentiality")}>
        ${n.map(s=>a`<option value=${s}>${s||"(unset)"}</option>`)}
      </select>
    </div>`}renderForm(){let t=Object.keys(this.changes()).length>0;return a`<form @submit=${this.save}>
      <div class="panel">
        <div>
          <label for="definition">Definition</label>
          <textarea
            id="definition"
            name="definition"
            rows="4"
            .value=${pe(this.draft.definition)}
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
    </form>`}render(){let{entity:t}=this,n=t?[t.domain,t.objectType,t.technicalName].join(" · "):"";return a`
      ${t?a`<erpl-page-header entity title=${t.displayName||t.technicalName} subtitle=${n}>
            </erpl-page-header>
            ${this.renderForm()}`:p}
      ${t===null?a`<p class="muted">Entity not found</p>`:p}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:p}
      ${this.transport&&this.entityId&&t===void 0&&!this.error?a`<p class="meta">Loading…</p>`:p}
    `}};D.styles=[w,x`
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
    `],d([f({attribute:"entity-id"})],D.prototype,"entityId",2),d([S({context:k,subscribe:!0}),f({attribute:!1})],D.prototype,"transport",2),d([v()],D.prototype,"entity",2),d([v()],D.prototype,"initial",2),d([v()],D.prototype,"draft",2),d([v()],D.prototype,"saving",2),d([v()],D.prototype,"error",2),D=d([$("erpl-curate")],D);var He=ft(class extends X{constructor(){super(...arguments),this.key=p}render(e,r){return this.key=e,r}update(e,[r,t]){return r!==this.key&&(bt(e),this.key=r),t}});var ze=(e,r,t)=>{let n=new Map;for(let s=r;s<=t;s++)n.set(e[s],s);return n},qe=ft(class extends X{constructor(e){if(super(e),e.type!==K.CHILD)throw Error("repeat() can only be used in text expressions")}dt(e,r,t){let n;t===void 0?t=r:r!==void 0&&(n=r);let s=[],i=[],o=0;for(let c of e)s[o]=n?n(c,o):o,i[o]=t(c,o),o++;return{values:i,keys:s}}render(e,r,t){return this.dt(e,r,t).values}update(e,[r,t,n]){let s=Be(e),{values:i,keys:o}=this.dt(r,t,n);if(!Array.isArray(s))return this.ut=o,i;let c=this.ut??=[],l=[],g,C,h=0,y=s.length-1,_=0,T=i.length-1;for(;h<=y&&_<=T;)if(s[h]===null)h++;else if(s[y]===null)y--;else if(c[h]===o[_])l[_]=Z(s[h],i[_]),h++,_++;else if(c[y]===o[T])l[T]=Z(s[y],i[T]),y--,T--;else if(c[h]===o[T])l[T]=Z(s[h],i[T]),vt(e,l[T+1],s[h]),h++,T--;else if(c[y]===o[_])l[_]=Z(s[y],i[_]),vt(e,s[h],s[y]),y--,_++;else if(g===void 0&&(g=ze(o,_,T),C=ze(c,h,y)),g.has(c[h]))if(g.has(c[y])){let q=C.get(o[_]),Wt=q!==void 0?s[q]:null;if(Wt===null){let fe=vt(e,s[h]);Z(fe,i[_]),l[_]=fe}else l[_]=Z(Wt,i[_]),vt(e,s[h],Wt),s[q]=null;_++}else Ut(s[y]),y--;else Ut(s[h]),h++;for(;_<=T;){let q=vt(e,l[T+1]);Z(q,i[_]),l[_++]=q}for(;h<=y;){let q=s[h++];q!==null&&Ut(q)}return this.ut=o,bt(e,l),N}});var H=class extends b{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(t){let n=new Set(this.open);n.delete(t)||n.add(t),this.open=n}cells(t,n=""){return t.map((s,i)=>a`<div class="cell ${n}" style="flex-grow:${this.columns?.[i]??1}">${s}</div>`)}renderRow(t,n,s){let i=t.detail!==void 0&&t.detail!==null,o=i&&this.open.has(n),c=i?()=>this.toggle(n):t.onClick,l=g=>{g.target!==g.currentTarget||g.key!=="Enter"&&g.key!==" "||(g.preventDefault(),c?.())};return a`<div class="item">
      <div
        class="line row"
        role=${c?"button":p}
        tabindex=${c?"0":p}
        aria-expanded=${i?String(o):p}
        @click=${c??p}
        @keydown=${c?l:p}
      >
        ${s?a`<span class="chevron" aria-hidden="true">${i?o?"▾":"▸":""}</span>`:p}
        ${this.cells(t.cells)}
      </div>
      ${o?a`<div class="detail">${t.detail}</div>`:p}
    </div>`}render(){let t=this.rows.some(n=>n.detail!==void 0&&n.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${t?a`<span class="chevron"></span>`:p}
            ${this.cells(this.header.map(n=>n.toUpperCase()),"caps")}
          </div>`:p}
      ${qe(this.rows,(n,s)=>n.id??`#${s}`,(n,s)=>this.renderRow(n,n.id??`#${s}`,t))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:p}
    `}};H.styles=[w,G,x`
      .line { display: flex; align-items: center; gap: var(--space-sm); min-height: 30px; padding: 5px 0; }
      .cell { flex-basis: 0; min-width: 0; overflow-wrap: anywhere; }
      .chevron { width: 12px; flex: none; color: var(--ink-subtle); }
      .head { border-bottom: 1px solid var(--line); }
      .item + .item { border-top: 1px solid var(--line); }
      .row[tabindex] { cursor: pointer; }
      .row[tabindex]:hover { background: var(--inset-bg); }
      .detail { background: var(--inset-bg); padding: var(--space-xs) var(--space-sm) var(--space-xs) 24px; }
      .empty { padding: var(--space-xs) 0; color: var(--ink-subtle); }
    `],d([f({attribute:!1})],H.prototype,"header",2),d([f({attribute:!1})],H.prototype,"rows",2),d([f({attribute:!1})],H.prototype,"columns",2),d([f({attribute:"empty-text"})],H.prototype,"emptyText",2),d([v()],H.prototype,"open",2),H=d([$("erpl-divided-table")],H);var xt=class extends b{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(t=>a`<dt class="muted">${t.label}</dt><dd class=${t.mono?"mono":""}>${t.value??""}</dd>`)}
    </dl>`}};xt.styles=[w,x`
      dl { display: grid; grid-template-columns: var(--kv-key-width, 160px) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
    `],d([f({attribute:!1})],xt.prototype,"entries",2),xt=d([$("erpl-kv-table")],xt);function Ht(e,r){return e===null?null:e?r?`Yes (${r})`:"Yes":"No"}function ue(e){return e.constant!==null?`constant '${e.constant}'`:e.source??(e.isNull?"null":"")}function Je(e){let r=Array.from({length:Math.max(e.leftFields.length,e.rightFields.length)},(n,s)=>`${e.leftFields[s]??"?"} = ${e.rightFields[s]??"?"}`).join(", "),t=Object.entries(e.properties).map(([n,s])=>`${n} ${s}`);return[r,...t].filter(Boolean).join(" · ")}function me(e,r){return e?r?a`${e} (${r})`:e:null}function Fe(e,r){return[e.formula,e.constant!==null?`constant '${e.constant}'`:null,e.lookupObject!==null?a`${["lookup",e.lookupType].filter(Boolean).join(" ")} ${r(e.lookupObject)}`:null,[e.routineClass,e.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((n,s)=>a`${s?" · ":""}${n}`)}function Ve(e){return[e.kind,[e.className,e.method].filter(Boolean).join("=>"),e.field].filter(Boolean).join(" · ")}var zt=()=>({refs:new Map,inputs:new Map});async function Ke(e){let r=await e(),t=[...r.edges];for(;r.nextCursor!==null;)r=await e(r.nextCursor),t.push(...r.edges);return t}async function We(e,r){let t=zt(),{id:n,bw:s}=r;if(!s||!(s.infoObject||s.hcpr||s.trfn))return t;let i=async()=>{let c=await Ke(l=>e.edgesFrom(n,{maxResults:500,cursor:l}));for(let l of c)l.resolution==="resolved"&&l.toTechnicalName&&t.refs.set(l.toTechnicalName,l.toId)},o=async()=>{let c=await Ke(l=>e.whereUsed(n,{maxResults:500,cursor:l}));for(let l of c)l.kind==="hcpr_input"&&l.fromTechnicalName&&t.inputs.set(l.fromTechnicalName,l.fromId)};return await Promise.allSettled([i(),s.hcpr?o():Promise.resolve()]),t}var Qr=200,Xr={NAV:"navigation",DIS:"display"},he=e=>e.filter(r=>r.value!==null&&r.value!==void 0&&r.value!==""),z=class extends b{constructor(){super(...arguments);this.references=zt();this.filter="";this.showUnread=!1}willUpdate(t){t.has("entity")&&(this.filter="",this.showUnread=!1),(t.has("entity")||t.has("transport"))&&this.resolve()}async resolve(){let{entity:t,transport:n}=this;if(this.references=zt(),!t||!n)return;let s=await We(n,t);t===this.entity&&n===this.transport&&(this.references=s)}name(t,n=this.references.refs){if(!t)return t;let s=n.get(t);if(!s)return t;let i={name:"entity",id:s};return a`<a href=${B(i)} @click=${o=>V(this,o,i)}>${t}</a>`}block(t,n,s){return a`<section data-block=${t}>
      <erpl-section-label .text=${n}></erpl-section-label>
      ${s}
    </section>`}unread(t){if(t.schemaComplete)return p;let n=Math.max(t.unknownPartsTotal,t.unknownParts.length),s=n?`${n} ${n===1?"part":"parts"} not read`:"Some parts not read",i=n-t.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${s} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul class="mono">${t.unknownParts.map(o=>a`<li>${o}</li>`)}</ul>
            ${i>0?a`<p class="meta">… and ${i} more</p>`:p}`:p}
    </div>`}infoObject(t){let n=t.stockCoverage,s=[t.textsLanguageDependent?"language-dependent":"",t.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),i=(g,C)=>({label:g,value:C&&this.name(C),mono:!0}),o=t.exceptionAggregation?{label:"Exception aggregation",value:t.exceptionRefIobj?a`${t.exceptionAggregation} by ${this.name(t.exceptionRefIobj)}`:t.exceptionAggregation}:i("Reference characteristic",t.exceptionRefIobj),c=he([{label:"Type",value:t.iobjType},{label:"Aggregation",value:t.aggregation},o,i("Unit",t.unitIobj),{label:"Fixed unit",value:t.fixedUnit},{label:"Fixed currency",value:t.fixedCurrency},{label:"Decimals",value:t.decimals},{label:"Non-cumulative",value:t.isNonCumulative?"Yes":null},i("Inflow",t.inflowIobj),i("Outflow",t.outflowIobj),i("Value change",t.valueChangeIobj),{label:"Stock coverage periods",value:n?.periods},{label:"Stock coverage calculation",value:n?.calculationType},i("Stock key figure",n?.stockKeyfigure??null),i("Demand key figure",n?.demandKeyfigure??null),{label:"Time granularity",value:n?.timeGranularity},{label:"Compounded with",value:t.compounding.length?t.compounding.map((g,C)=>a`${C?", ":""}${this.name(g)}`):null,mono:!0},{label:"Master data",value:Ht(t.hasMasterData)},{label:"Texts",value:Ht(t.hasTexts,s)},{label:"Hierarchies",value:Ht(t.hasHierarchies,t.hierarchyTimeDependency)}]),l=t.attributes.map(g=>({id:g.name,cells:[a`<span class="mono">${this.name(g.name)}</span>`,[g.type&&(Xr[g.type]??g.type),g.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${g.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${c}></erpl-kv-table>`)}
      ${l.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${l}
          ></erpl-divided-table>`):p}
    `}nodes(t){let n=[...t.nodes];for(let{node:s}of t.inputs)n.some(i=>i.name===s)||n.push({name:s,type:null,isDefault:!1,joins:[]});return n.map(s=>{let i=t.inputs.filter(o=>o.node===s.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(t.mappings.filter(c=>c.node===s.name&&c.input===o.input).length)]}));return this.block(`node-${s.name}`,`${s.type??"node"} ${s.name}`,a`
        ${s.joins.map(o=>a`<p class="join mono">Join: ${Je(o)}</p>`)}
        ${i.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${i}
            ></erpl-divided-table>`:p}
      `)})}mappings(t){if(!t.mappings.length)return p;let n=this.filter.trim().toLowerCase(),s=n?t.mappings.filter(l=>[l.target,ue(l),l.input,l.node].some(g=>g.toLowerCase().includes(n))):t.mappings,i=new Set(t.mappings.map(l=>l.node)).size>1,o=s.slice(0,Qr).map(l=>({id:`${l.node}/${l.input}/${l.target}`,cells:[a`<span class="mono">${this.name(l.target)}</span>`,a`<span class="mono">← ${ue(l)}</span>`,a`<span class="mono muted">${l.input}</span>`,...i?[a`<span class="mono muted">${l.node}</span>`]:[]]})),c=s.length-o.length;return this.block("mappings","Mappings",a`
      <input
        type="search"
        aria-label="Filter mappings"
        placeholder="Filter ${t.mappings.length} mappings by field or input"
        .value=${this.filter}
        @input=${l=>this.filter=l.target.value}
      />
      <erpl-divided-table
        .header=${["Target","Source","Input",...i?["Node"]:[]]}
        .rows=${o}
        empty-text="No mapping matches"
      ></erpl-divided-table>
      ${c>0?a`<p class="meta">${c} more — narrow the filter.</p>`:p}
    `)}transformation(t){let n=he([{label:"Source",value:me(this.name(t.sourceName),t.sourceType),mono:!0},{label:"Target",value:me(this.name(t.targetName),t.targetType),mono:!0}]),s=t.rules.map((o,c)=>({id:`rule-${c}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${Fe(o,l=>this.name(l))}</span>`]})),i=t.routines.map((o,c)=>({id:`routine-${c}`,cells:[a`<span class="mono">${Ve(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`)}
      ${s.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${s}
          ></erpl-divided-table>`):p}
      ${i.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${i}></erpl-divided-table>`):p}
    `}other(t){if(t.infoObject||t.adso||t.hcpr||t.trfn)return p;let n=Object.keys(t.raw).filter(s=>s!=="schema_complete"&&!s.startsWith("unknown_parts"));return n.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${n.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):p}render(){let t=this.entity?.bw;if(!t)return p;let n=t.adso?he([{label:"Model type",value:t.adso.modelType},...t.adso.rows]):[];return a`
      ${this.unread(t)}
      ${t.infoObject?this.infoObject(t.infoObject):p}
      ${t.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`):p}
      ${t.hcpr?[this.nodes(t.hcpr),this.mappings(t.hcpr)]:p}
      ${t.trfn?this.transformation(t.trfn):p}
      ${this.other(t)}
    `}};z.styles=[w,x`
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
    `],d([f({attribute:!1})],z.prototype,"entity",2),d([S({context:k,subscribe:!0}),f({attribute:!1})],z.prototype,"transport",2),d([v()],z.prototype,"references",2),d([v()],z.prototype,"filter",2),d([v()],z.prototype,"showUnread",2),z=d([$("erpl-bw-section")],z);var j=e=>typeof e=="object"&&e!==null&&!Array.isArray(e),M=e=>j(e)?e:null,R=e=>Array.isArray(e)?e.filter(j):[],u=e=>typeof e=="string"?e:null;function m(e){return typeof e=="string"?e===""?null:e:typeof e=="number"||typeof e=="boolean"?String(e):null}var W=e=>Array.isArray(e)?e.map(m).filter(r=>r!==null):[],A=e=>typeof e=="number"?Math.trunc(e):null,O=e=>typeof e=="boolean"?e:null;function qt(e,r){let t=s=>Date.UTC(s.getFullYear(),s.getMonth(),s.getDate()),n=Math.round((t(r)-t(e))/864e5);return n===0?"today":n===1?"yesterday":n>1&&n<=7?`${n} days ago`:new Date(t(e)).toISOString().slice(0,10)}function Ye(e){return["changed","added","removed","unchanged"].filter(t=>(e[t]??0)>0).map(t=>`${e[t]} ${t}`).join(" · ")||"No changes"}var Zr=7;function Qe(e){if(!e)return null;let r=new Date(e.replace(" ","T"));return Number.isNaN(r.getTime())?null:r}function Xe(e,r){let t=Qe(e.extractedAt);return[e.domain,e.objectType,e.technicalName,t&&`extracted ${qt(t,r)}`].filter(Boolean).join(" · ")}function Ze(e,r){if(e.bw&&(!e.bw.schemaComplete||e.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(e.isCurated)return{kind:"success",label:"Curated"};let t=Qe(e.extractedAt),n=s=>Date.UTC(s.getFullYear(),s.getMonth(),s.getDate());return t&&(n(r)-n(t))/864e5>Zr?{kind:"neutral",label:"Stale"}:null}var tn=["Public","Internal","Confidential"];function en(e){return tn.find(t=>t.toLowerCase()===e?.toLowerCase())??e}var tr=e=>e.filter(r=>!!r.value);function er(e){return tr([{label:"Definition",value:e.bizDefinition},{label:"Owner",value:e.bizOwner},{label:"Line of business",value:e.bizLob},{label:"Confidentiality",value:en(e.bizConfidentiality)},{label:"Curated by",value:e.bizCuratedBy},{label:"Curated at",value:e.bizCuratedAt?.slice(0,16)}])}function rr(e){if(!e.dataType)return"";let r=e.notes?.precision,t=e.length??(typeof r=="number"?r:null);return t===null?e.dataType:`${e.dataType}(${e.decimals?`${t},${e.decimals}`:t})`}function rn(e){return j(e)?[[e.low,e.high].filter(t=>t!==void 0&&t!=="").join(" – "),e.text].filter(Boolean).join(" "):String(e)}var nn=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function sn(e){return e.annotations?e.annotations.map(String):Object.entries(e.notes??{}).filter(([r,t])=>!nn.has(r)&&!(r==="info_object"&&t===e.name)).map(([r,t])=>`${r}: ${typeof t=="object"?JSON.stringify(t):t}`)}var Ge=e=>e.length?a`${e.map(r=>a`<div>${r}</div>`)}`:null;function nr(e){return tr([{label:"Check table",value:e.checkTable,mono:!0},{label:"Fixed values",value:Ge((e.fixedValues??[]).map(rn))},{label:"Aggregation",value:e.aggregation},{label:"Unit",value:e.unit,mono:!0},{label:"Exception aggregation",value:e.exceptionAggregation},{label:"Non-cumulative",value:e.nonCumulative?"Yes":null},{label:"Formula",value:e.formula,mono:!0},{label:"Source expression",value:e.sourceExpression,mono:!0},{label:"Annotations",value:Ge(sn(e)),mono:!0}])}var L=class extends b{constructor(){super(...arguments);this.entityId="";this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=t=>{let n=this.renderRoot.querySelector(".more");n&&!t.composedPath().includes(n)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(t){(t.has("entityId")||t.has("transport"))&&this.load()}async load(){let t=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let n=await this.transport.getEntity(this.entityId);t===this.request&&(this.entity=n)}catch(n){t===this.request&&(this.failure=n instanceof Error?n.message:String(n))}}closeMenu(t){t.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(t,n){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,dt(this,n)}}>${t}</button>`}link(t,n,s=""){return a`<a class=${s} href=${B(t)}
      @click=${i=>V(this,i,t)}>${n}</a>`}renderHeader(t,n){let s=Ze(t,n);return a`<header>
      <erpl-page-header entity title=${t.displayName||t.technicalName}>
        ${s?a`<erpl-pill slot="pill" kind=${s.kind}>${s.label}</erpl-pill>`:p}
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
      <div class="subtitle mono">${Xe(t,n)}</div>
    </header>`}renderContext(t){let n=er(t);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${n.length?a`<erpl-kv-table .entries=${n}></erpl-kv-table>`:a`<p class="muted">Not curated yet ·
            ${this.link({name:"curate",id:t.id},"Add business context")}</p>`}
    </section>`}renderFields(t){if(!t.fields.length)return p;let n=t.fields.map(s=>{let i=nr(s);return{id:s.name,cells:[a`<span class="mono">${s.name}</span>${s.isKey?a` <span class="meta">key</span>`:p}`,s.role?.replace(/_/g," ")??"",a`<span class="mono">${rr(s)}</span>`,s.description??""],detail:i.length?a`<erpl-kv-table .entries=${i}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${He(t.id,a`<erpl-divided-table .header=${["Name","Role","Type","Description"]}
          .columns=${[3,2,2,4]} .rows=${n}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let t=this.entity;if(t===void 0)return a`<p class="note">Loading…</p>`;if(t===null)return a`<p class="note">This entity is not in the catalog.</p>`;let n=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(t,n)} ${this.renderContext(t)}
      ${t.bw?a`<erpl-bw-section .entity=${t} .transport=${this.transport}></erpl-bw-section>`:p}
      ${this.renderFields(t)}
    </div>`}};L.styles=[w,x`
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
    `],d([f({attribute:"entity-id"})],L.prototype,"entityId",2),d([S({context:k,subscribe:!0}),f({attribute:!1})],L.prototype,"transport",2),d([f({attribute:!1})],L.prototype,"now",2),d([v()],L.prototype,"entity",2),d([v()],L.prototype,"failure",2),d([v()],L.prototype,"menuOpen",2),L=d([$("erpl-entity-page")],L);var ut=class extends b{constructor(){super(...arguments);this.entityId=""}render(){return a`<p class="meta">Entity rail: not built yet</p>`}};ut.styles=[w],d([f({attribute:"entity-id"})],ut.prototype,"entityId",2),d([S({context:k,subscribe:!0}),f({attribute:!1})],ut.prototype,"transport",2),ut=d([$("erpl-entity-rail")],ut);var on=100,an=50,ln=150,E=class extends b{constructor(){super(...arguments);this.selectedId="";this.domain="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.error="";this.searches=0}willUpdate(t){t.has("transport")&&(this.types=void 0,this.listings=new Map,this.loadTree()),(t.has("transport")||t.has("domain"))&&this.text&&this.runSearch()}disconnectedCallback(){super.disconnectedCallback(),clearTimeout(this.timer),this.timer=void 0}async attempt(t){this.error="";try{await t()}catch(n){this.error=n instanceof Error?n.message:String(n)}}loadTree(){let t=this.transport;if(t)return this.attempt(async()=>{let[n,s]=await Promise.all([t.objectTypes(),t.objectSubtypes()]);t===this.transport&&(this.types=n,this.subtypes=s)})}loadRows(t,n){let s=this.transport;if(s)return this.attempt(async()=>{let i=this.listings.get(t),o=await s.search("",{...n,maxResults:on,cursor:i?.nextCursor??void 0});s!==this.transport||this.listings.get(t)!==i||(this.listings=new Map(this.listings).set(t,{entities:[...i?.entities??[],...o.hits.map(c=>c.entity)],nextCursor:o.hasMore?o.nextCursor:null}))})}async runSearch(t=!1){clearTimeout(this.timer),this.timer=void 0;let n=++this.searches,s=this.transport,i=this.text,o=t?this.hits:null;if(!i||!s){this.hits=null,this.error="";return}await this.attempt(async()=>{let c=await s.search(i,{domain:this.domain||void 0,maxResults:an,cursor:o?.nextCursor??void 0});n===this.searches&&(this.hits={entities:[...o?.entities??[],...c.hits.map(l=>l.entity)],nextCursor:c.hasMore?c.nextCursor:null})})}onInput(){this.text=this.input.value.trim(),clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),ln)}toggle(t,n){let s=new Set(this.toggled);s.delete(t)||s.add(t),this.toggled=s,n&&s.has(t)&&!this.listings.has(t)&&n()}onKeyDown(t){let n=[...this.renderRoot.querySelectorAll("[data-item]")],s=t.composedPath()[0],i=n.indexOf(s),{key:o}=t;if(o==="ArrowDown")n[Math.min(i+1,n.length-1)]?.focus();else if(o==="ArrowUp"&&i>=0)(n[i-1]??this.input).focus();else if(o==="Enter"&&s===this.input)this.timer!==void 0?this.runSearch():this.hits?.entities[0]&&dt(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&s.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&s.getAttribute("aria-expanded")==="true")s.click();else return;t.preventDefault()}renderRow(t,n){let s={name:"entity",id:t.id},i=t.displayName&&t.displayName!==t.technicalName;return a`<a
      class="item row level-${n}"
      data-item
      href=${B(s)}
      aria-current=${t.id===this.selectedId?"page":p}
      @click=${o=>V(this,o,s)}
    >
      <span class="mono">${t.technicalName}</span>
      ${i?a`<span class="meta" title=${t.displayName}>${t.displayName}</span>`:p}
    </a>`}renderMore(t,n){return a`<button class="item more level-${t}" data-item @click=${n}>Show more</button>`}renderNode(t,n,s,i,o,c){return a`<button
      class="item node level-${i}"
      data-item
      aria-expanded=${String(o)}
      @click=${()=>this.toggle(t,c)}
    >
      <span class="name">${n}</span><span class="meta">${s}</span>
    </button>`}renderListing(t,n,s,i){let o=this.listings.get(t);if(!o)return p;let c=i?o.entities.filter(i):o.entities;return a`${c.map(l=>this.renderRow(l,s))}
    ${o.nextCursor!==null?this.renderMore(s,()=>this.loadRows(t,n)):p}`}renderType({domain:t,objectType:n,count:s}){let i=`${t}/${n}`,o=this.toggled.has(i),c={domain:t,objectType:n},l=this.subtypes.filter(h=>h.domain===t&&h.objectType===n),g=s>l.reduce((h,y)=>h+y.count,0),C=g?()=>this.loadRows(i,c):void 0;return a`${this.renderNode(i,n,s,1,o,C)}
    ${o?a`${l.map(h=>{let y=`${i}/${h.objectSubtype}`,_={...c,objectSubtype:h.objectSubtype},T=this.toggled.has(y);return a`${this.renderNode(y,h.objectSubtype,h.count,2,T,()=>this.loadRows(y,_))}
          ${T?this.renderListing(y,_,3):p}`})}
        ${g?this.renderListing(i,c,2,h=>!h.objectSubtype):p}`:p}`}renderTree(){if(!this.types)return p;let t=this.types.filter(n=>!this.domain||n.domain===this.domain);return t.length?[...new Set(t.map(n=>n.domain))].map(n=>{let s=t.filter(c=>c.domain===n),i=!this.toggled.has(n),o=s.reduce((c,l)=>c+l.count,0);return a`${this.renderNode(n,n,o,0,i)}
      ${i?s.map(c=>this.renderType(c)):p}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderHits(t){return t.entities.length?a`${t.entities.map(n=>this.renderRow(n,0))}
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
            <a href=${B({name:"discover"})} @click=${t=>V(this,t,{name:"discover"})}>All domains</a>
          </div>`:p}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:p}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};E.styles=[w,x`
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
    `],d([f({attribute:"selected-id"})],E.prototype,"selectedId",2),d([f()],E.prototype,"domain",2),d([S({context:k,subscribe:!0}),f({attribute:!1})],E.prototype,"transport",2),d([v()],E.prototype,"types",2),d([v()],E.prototype,"subtypes",2),d([v()],E.prototype,"toggled",2),d([v()],E.prototype,"listings",2),d([v()],E.prototype,"text",2),d([v()],E.prototype,"hits",2),d([v()],E.prototype,"error",2),d([Me("input")],E.prototype,"input",2),E=d([$("erpl-catalog-explorer")],E);var et=class extends b{constructor(){super(...arguments);this.selectedId="";this.domain=""}render(){return a`<erpl-catalog-explorer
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
      </div>`}};et.styles=[w,x`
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
    `],d([f({attribute:"selected-id"})],et.prototype,"selectedId",2),d([f()],et.prototype,"domain",2),d([S({context:k,subscribe:!0}),f({attribute:!1})],et.prototype,"transport",2),et=d([$("erpl-discover")],et);var ir=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],Jt=(e,r)=>e<r?-1:e>r?1:0;function or(e){let r=new Map;for(let t of e){let n=u(t.package_or_infoarea);if(!n)continue;let s=u(t.domain)??"",i=s==="BW",o=u(t.system_sid)??"",c=`${i?"infoarea":"package"} ${o} ${n}`,l=r.get(c)??{key:c,name:n,infoarea:i,sid:o,domains:[],count:0};l.domains.includes(s)||(l.domains=[...l.domains,s].sort(Jt)),l.count+=1,r.set(c,l)}return[...r.values()].sort((t,n)=>Jt(t.domains[0],n.domains[0])||Jt(t.name,n.name)||Jt(t.sid,n.sid))}function ar(e){let r=e.next_cursor;return{hits:R(e.hits),next:e.has_more===!0&&typeof r=="number"?r:null}}var sr=e=>/^[\w./<>-]+$/.test(e)?e:`'${e.replaceAll("'","'\\''")}'`;function lr(e,r,t){let n=e.infoarea?"--infoarea":"--package";return`erpl-adt catalog build --sid ${sr(r||"<SID>")} ${n} ${sr(e.name)} --format ${t}`}var cn=500,I=class extends b{constructor(){super(...arguments);this.error="";this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(t){t.has("transport")&&this.load()}async load(){let t=this.transport;if(this.scopes=void 0,this.error="",!!t)try{let n=[],s;do{let i=ar(await t.callTool("catalog_search",{query:"",max_results:cn,cursor:s}));n.push(...i.hits),s=i.next??void 0}while(s!==void 0&&t===this.transport);t===this.transport&&(this.scopes=or(n))}catch(n){t===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}async copy(t){try{await navigator.clipboard.writeText(t),this.copied="yes"}catch{this.copied="failed"}}renderScopes(t,n){let s=new Set(t.map(i=>i.sid)).size>1;return a`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${t.map(i=>a`<label class="scope">
            <input
              type="radio"
              name="scope"
              .value=${i.key}
              .checked=${i.key===n.key}
              @change=${()=>{this.selected=i.key,this.copied="no"}}
            />
            <span class="name mono">${i.name}</span>
            <span class="meta">${i.infoarea?"InfoArea":"Package"}</span>
            <span class="meta">${i.domains.join(", ")}</span>
            <span class="meta">${i.count} ${i.count===1?"object":"objects"}</span>
            ${s?a`<span class="meta mono">${i.sid}</span>`:p}
          </label>`)}
      </div>
    </section>`}renderFormats(){return a`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${ir.map(t=>a`<label class="tile">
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
    </section>`}renderCommand(t){let n=t.sid||this.typedSid,s=lr(t,n,this.format),i=this.format==="openmetadata"&&!t.domains.some(o=>o==="DDIC"||o==="CDS");return a`<section>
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
        <code class="mono">${s}</code>
        <button type="button" ?disabled=${!n} @click=${()=>this.copy(s)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:p}
      ${i?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:p}
      <p class="note meta">
        Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let t=this.scopes,n=t?.find(s=>s.key===this.selected)??t?.[0];return a`
      <erpl-page-header title="Export" subtitle="Build a fresh feed from SAP with the command line"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:p}
      ${t&&n?[this.renderScopes(t,n),this.renderFormats(),this.renderCommand(n)]:p}
      ${t&&!n?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:p}
      ${this.transport&&!t&&!this.error?a`<p class="meta">Loading…</p>`:p}
    `}};I.styles=[w,G,x`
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
    `],d([S({context:k,subscribe:!0}),f({attribute:!1})],I.prototype,"transport",2),d([v()],I.prototype,"scopes",2),d([v()],I.prototype,"error",2),d([v()],I.prototype,"selected",2),d([v()],I.prototype,"format",2),d([v()],I.prototype,"typedSid",2),d([v()],I.prototype,"copied",2),I=d([$("erpl-feed-export")],I);var rt=class extends b{constructor(){super(...arguments);this.entityId="";this.lens="used-by"}render(){return a`<p class="meta">Relationships: not built yet</p>`}};rt.styles=[w],d([f({attribute:"entity-id"})],rt.prototype,"entityId",2),d([f()],rt.prototype,"lens",2),d([S({context:k,subscribe:!0}),f({attribute:!1})],rt.prototype,"transport",2),rt=d([$("erpl-relationships")],rt);var dr=e=>e.slice(0,16);function pn(e){let[r,t,n]=e.slice(0,10).split("-").map(Number);return!r||!t||!n?dr(e):`${qt(new Date(r,t-1,n),new Date)} ${e.slice(11,16)}`}function cr(e,r){if(e==="ok"||e==="")return p;let t=e.charAt(0).toUpperCase()+e.slice(1);return a`<erpl-pill slot=${r??p} kind="warning">${t}</erpl-pill>`}var pr=e=>e.finishedAt||e.startedAt,nt=class extends b{constructor(){super(...arguments);this.error=""}willUpdate(t){t.has("transport")&&this.load()}async load(){let t=this.transport;if(this.data=void 0,this.error="",!!t)try{let[n,s]=await Promise.all([t.stats(),t.syncStatus()]);t===this.transport&&(this.data={stats:n,runs:s})}catch(n){t===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}renderStrip(t){let n=[["Entities",t.entityCount],["Fields",t.fieldCount],["Edges",t.edgeCount],["Unresolved",t.unresolvedEdgeCount,t.unresolvedEdgeCount>0],["Curated",t.curatedEntityCount]];return a`<div class="strip">
      ${n.map(([s,i,o])=>a`<div class="stat">
          <div class="caps">${s.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${i}</div>
        </div>`)}
    </div>`}renderRuns(t){let n=t.map(s=>({id:s.id,cells:[a`<span class="mono">${dr(pr(s))}</span>`,s.scope,a`<span class="muted">${s.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${Ye(s)}</span>${cr(s.status)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[2,3,2,4]}
        .rows=${n}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let t=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${t?`Last run ${pn(pr(t))} · ${t.scope}`:""}>
        ${t?cr(t.status,"pill"):p}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:p}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:p}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:p}
    `}};nt.styles=[w,G,x`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],d([S({context:k,subscribe:!0}),f({attribute:!1})],nt.prototype,"transport",2),d([v()],nt.prototype,"data",2),d([v()],nt.prototype,"error",2),nt=d([$("erpl-sync-status")],nt);var Y=class extends b{constructor(){super();this.route={name:"discover"};this.addEventListener(le,t=>{t.stopPropagation(),this.router?.navigate(t.detail.route)})}connectedCallback(){super.connectedCallback(),this.router=new Bt,this.route=this.router.route,this.router.subscribe(t=>this.route=t)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}render(){let t=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <main class=${t?"flush":""}>${this.view(this.route)}</main>`}view(t){switch(t.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${t.name==="entity"?t.id:""}
          domain=${t.name==="discover"&&t.domain||p}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${t.id} lens=${t.lens??"used-by"}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${t.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export></erpl-feed-export>`}}};Y.styles=[w,x`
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
    `],d([oe({context:k}),f({attribute:!1})],Y.prototype,"transport",2),d([v()],Y.prototype,"route",2),Y=d([$("erpl-app-shell")],Y);function dn(e){return{periods:A(e.periods),calculationType:m(e.calculation_type),stockKeyfigure:m(e.stock_keyfigure),demandKeyfigure:m(e.demand_keyfigure),timeGranularity:m(e.time_granularity)}}function un(e){let r=M(e.infoobject);if(!r)return null;let t=M(r.stock_coverage),n=m(r.iobj_type),s=m(r.inventory_type);return{iobjType:n,aggregation:m(r.aggregation),exceptionAggregation:m(r.exception_aggregation),exceptionRefIobj:m(r.exception_ref_iobj),unitIobj:m(r.unit_iobj),fixedUnit:m(r.fixed_unit),fixedCurrency:m(r.fixed_currency),decimals:A(r.decimals),inventoryType:s,inflowIobj:m(r.inflow_iobj),outflowIobj:m(r.outflow_iobj),valueChangeIobj:m(r.value_change_iobj),stockCoverage:t&&dn(t),hasMasterData:O(r.has_master_data),hasTexts:O(r.has_texts),textsLanguageDependent:O(r.texts_language_dependent),textsTimeDependent:O(r.texts_time_dependent),hasHierarchies:O(r.has_hierarchies),hierarchyTimeDependency:m(M(r.hierarchy_props)?.time_dependency),compounding:W(R(e.iobj_compounding).map(i=>i.compound_iobj)),attributes:R(e.iobj_attributes).map(i=>({name:m(i.attribute_iobj)??"",type:m(i.attr_type),timeDependent:O(i.time_dependent),navName:m(i.nav_name)})),isKeyFigure:n==="KYF",isNonCumulative:s==="1"||s==="2"}}var ur={activate_data:["Activate data","activateData"],write_changelog:["Write change log","writeChangelog"],unique_records:["Unique data records","uniqueDataRecords"],direct_update:["Direct update","directUpdate"],planning_mode:["Planning mode","planningMode"],is_ncum:["Non-cumulative key figures","isNcum"],snapshot:["Snapshot scenario","snapShotScenario"],cube_delta_only:["Cube delta only","cubeDeltaOnly"]};function mn(e){let r=M(e.adso_settings);if(!r)return null;let t=new Set(["ncumtim",...Object.values(ur).map(([,i])=>i)]),n=[];for(let[i,[o]]of Object.entries(ur)){let c=O(r[i]);c!==null&&n.push({label:o,value:c?"Yes":"No"})}let s=m(r.ncum_time);s!==null&&n.push({label:"Non-cumulative time characteristic",value:s});for(let[i,o]of Object.entries(M(r.settings)??{})){let c=m(o);!t.has(i)&&c!==null&&n.push({label:i,value:c})}return{modelType:m(r.model_type),rows:n}}function hn(e){let r={};for(let[t,n]of Object.entries(e)){let s=m(n);s!==null&&(r[t]=s)}return{leftFields:W(e.left_fields),rightFields:W(e.right_fields),properties:r}}function gn(e){return["hcpr_settings","hcpr_nodes","hcpr_inputs","hcpr_mappings"].some(t=>t in e)?{nodes:R(e.hcpr_nodes).map(t=>({name:m(t.node)??"",type:m(t.node_type),isDefault:O(t.is_default)??!1,joins:R(t.joins).map(hn)})),inputs:R(e.hcpr_inputs).map(t=>({node:m(t.node)??"",input:m(t.input)??"",alias:m(t.alias),provider:m(t.provider),providerType:m(t.provider_type)})),mappings:R(e.hcpr_mappings).map(t=>({node:m(t.node)??"",input:m(t.input)??"",target:m(t.target_field)??"",source:m(t.source_field),constant:typeof t.constant=="string"?t.constant:null,isNull:O(t.is_null)??!1}))}:null}function fn(e){if(!["trfn_settings","trfn_rules","trfn_routines"].some(n=>n in e))return null;let t=M(e.trfn_settings);return{sourceName:m(t?.source_name),sourceType:m(t?.source_type),targetName:m(t?.target_name),targetType:m(t?.target_type),rules:R(e.trfn_rules).map(n=>({ruleId:m(n.rule_id),groupId:m(n.group_id),ruleType:m(n.rule_type),kind:m(n.kind),sourceFields:W(n.source_fields),targetFields:W(n.target_fields),formula:m(n.formula),constant:m(n.constant),lookupObject:m(n.lookup_object),lookupType:m(n.lookup_type),routineClass:m(n.routine_class),routineMethod:m(n.routine_method)})),routines:R(e.trfn_routines).map(n=>({kind:m(n.kind),className:m(n.class_name),method:m(n.method),field:m(n.field),source:m(n.abap_source)}))}}function mr(e){if(!j(e))return null;let r=W(e.unknown_parts);return{raw:e,infoObject:un(e),adso:mn(e),hcpr:gn(e),trfn:fn(e),schemaComplete:O(e.schema_complete)??!0,unknownParts:r,unknownPartsTotal:A(e.unknown_parts_total)??r.length}}function vn(e){let r=M(e?.exception_aggregation),t=m(r?.type);if(!r||t===null)return null;let n=W(r.ref_characteristics),s=n.length?n.join(", "):m(r.ref_characteristic);return s===null?t:`${t} by ${s}`}function bn(e){let r=M(e.annotations);return{name:u(e.name)??"",dataType:u(e.data_type),role:u(e.role),description:u(e.description),length:A(e.length),decimals:A(e.decimals),aggregation:u(e.aggregation),unit:u(e.unit),formula:u(e.formula),isKey:O(e.is_key)??!1,checkTable:u(e.check_table),fixedValues:Array.isArray(e.fixed_values)?e.fixed_values:null,sourceExpression:u(e.source_expression),annotations:Array.isArray(e.annotations)?e.annotations:null,notes:r,exceptionAggregation:vn(r),nonCumulative:r?.non_cumulative===!0}}function Ft(e){let r=u(e.biz_curated_by),t=u(e.biz_curated_at);return{id:u(e.id)??"",domain:u(e.domain)??"",objectType:u(e.object_type)??"",objectSubtype:u(e.object_subtype),technicalName:u(e.technical_name)??"",displayName:u(e.display_name)??"",packageOrInfoarea:u(e.package_or_infoarea),bizDefinition:u(e.biz_definition),bizOwner:u(e.biz_owner),bizLob:u(e.biz_lob),bizConfidentiality:u(e.biz_confidentiality),bizCuratedBy:r,bizCuratedAt:t,extractedAt:u(e.extracted_at),changedAt:u(e.changed_at),sourceTable:u(e.source_table),fields:R(e.fields).map(bn),bw:mr(e.bw),isCurated:r!==null||t!==null}}function hr(e){return{hits:R(e.hits).map(r=>({entity:Ft(r),score:typeof r.score=="number"?r.score:0})),hasMore:O(e.has_more)??!1,nextCursor:A(e.next_cursor)}}function gr(e){return{id:u(e.id)??"",fromId:u(e.from_id)??"",toId:u(e.to_id)??"",kind:u(e.kind)??"",resolution:u(e.resolution)??"",detail:M(e.detail),depth:A(e.depth),fromTechnicalName:u(e.from_technical_name),fromObjectType:u(e.from_object_type),fromDisplayName:u(e.from_display_name),toTechnicalName:u(e.to_technical_name),toObjectType:u(e.to_object_type),toDisplayName:u(e.to_display_name)}}function ge(e){return{edges:R(e.edges).map(gr),hasMore:O(e.has_more)??!1,nextCursor:A(e.next_cursor)}}function fr(e){return{chain:R(e.chain).map(gr),truncated:O(e.truncated)??!1,truncatedBy:u(e.truncated_by)}}function vr(e){return R(e.fields).map(r=>({name:u(r.name)??"",formula:u(r.formula)??""}))}function yn(e){return{id:u(e.id)??"",startedAt:u(e.started_at)??"",finishedAt:u(e.finished_at)??"",mode:u(e.mode)??"",scope:u(e.scope)??"",added:A(e.added)??0,changed:A(e.changed)??0,removed:A(e.removed)??0,unchanged:A(e.unchanged)??0,status:u(e.status)??""}}function br(e){return R(e.runs).map(yn)}function yr(e){let r=M(e.cache_last_run);return{entityCount:A(e.entity_count)??0,fieldCount:A(e.field_count)??0,edgeCount:A(e.edge_count)??0,unresolvedEdgeCount:A(e.unresolved_edge_count)??0,curatedEntityCount:A(e.curated_entity_count)??0,schemaVersion:A(e.schema_version)??0,cacheSyncedAt:u(e.cache_synced_at),cacheLastRun:r&&{finishedAt:u(r.finished_at)??"",scope:u(r.scope)??"",status:u(r.status)??""}}}function xr(e){return{domain:u(e.domain)??"",objectType:u(e.object_type)??"",count:A(e.count)??0}}function $r(e){return R(e.types).map(xr)}function wr(e){return R(e.subtypes).map(r=>({...xr(r),objectSubtype:u(r.object_subtype)??""}))}var P=class extends Error{constructor(t,n,s){super(n);this.kind=t;this.name="CatalogError";this.code=s}};function _r(e){let{code:r,message:t}=e??{};return new P("rpc",typeof t=="string"?t:"Unknown MCP error",typeof r=="number"?r:void 0)}function Cr(e){if(e instanceof P)return e;let r=e instanceof Error?e.message:String(e);return new P("transport",r)}var xn=e=>Object.fromEntries(Object.entries(e).filter(([,r])=>r!==void 0));function $n(e){let r=Array.isArray(e.content)?e.content[0]:void 0,t=j(r)&&typeof r.text=="string"?r.text:"The tool failed";try{let n=JSON.parse(t),s=j(n)&&j(n.error)?n.error:n;if(j(s)&&typeof s.message=="string")return new P("tool",s.message)}catch{}return new P("tool",t)}function wn(e){if(!j(e))throw new P("protocol","Empty response from the MCP server");if(e.isError===!0)throw $n(e);if(j(e.structuredContent))return e.structuredContent;let r=Array.isArray(e.content)?e.content[0]:void 0;if(j(r)&&typeof r.text=="string"){try{let t=JSON.parse(r.text);if(j(t))return t}catch{}throw new P("protocol","The tool returned no JSON object")}throw new P("protocol","The tool returned no content")}var Vt=class{async callTool(r,t={}){return wn(await this.toolsCall(r,xn(t)))}async search(r,t={}){return hr(await this.callTool("catalog_search",{query:r,mode:t.mode,max_results:t.maxResults,cursor:t.cursor,domain:t.domain,object_type:t.objectType,subtype:t.objectSubtype,curated_only:t.curatedOnly}))}async getEntity(r){try{return Ft(await this.callTool("catalog_get",{id:r}))}catch(t){if(t instanceof P&&t.message.startsWith("No entity with id"))return null;throw t}}async whereUsed(r,t={}){let n={id:r,max_results:t.maxResults,cursor:t.cursor};return ge(await this.callTool("catalog_where_used",n))}async edgesFrom(r,t={}){return ge(await this.callTool("catalog_edges",{id:r,kinds:t.kinds?.length?t.kinds:void 0,max_results:t.maxResults,cursor:t.cursor}))}async lineage(r,t={}){let n={id:r,max_depth:t.maxDepth};return fr(await this.callTool("catalog_lineage",n))}async driverTree(r){return vr(await this.callTool("catalog_driver_tree",{id:r}))}async syncStatus(r={}){let t={max_results:r.maxResults};return br(await this.callTool("catalog_sync_status",t))}async stats(){return yr(await this.callTool("catalog_stats"))}async objectTypes(r){let t={query:r||void 0};return $r(await this.callTool("catalog_object_types",t))}async objectSubtypes(r){let t={query:r||void 0};return wr(await this.callTool("catalog_object_subtypes",t))}async annotate(r,t){let{definition:n,owner:s,lob:i,confidentiality:o}=t;await this.callTool("catalog_annotate",{id:r,definition:n,owner:s,lob:i,confidentiality:o})}};var Kt=class extends Vt{constructor(t={}){super();this.nextId=1;this.url=`${(t.baseUrl??"").replace(/\/+$/,"")}/mcp`,this.fetch=t.fetch??((n,s)=>fetch(n,s)),this.timeoutMs=t.timeoutMs??3e4}async toolsCall(t,n){let s,i;try{s=await this.fetch(this.url,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify({jsonrpc:"2.0",id:this.nextId++,method:"tools/call",params:{name:t,arguments:n}}),signal:AbortSignal.timeout(this.timeoutMs)}),i=await s.text()}catch(c){throw Cr(c)}let o;try{o=JSON.parse(i)}catch{}if(o?.error)throw _r(o.error);if(!s.ok)throw new P("transport",`The catalog server answered HTTP ${s.status}`);if(!o)throw new P("protocol","The catalog server did not answer with JSON");return o.result}};var kr=document.querySelector("erpl-app-shell");kr instanceof Y&&(kr.transport=new Kt);
