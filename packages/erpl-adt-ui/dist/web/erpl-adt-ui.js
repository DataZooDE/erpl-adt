var Yr=Object.defineProperty;var Qr=Object.getOwnPropertyDescriptor;var p=(t,r,e,n)=>{for(var s=n>1?void 0:n?Qr(r,e):r,o=t.length-1,i;o>=0;o--)(i=t[o])&&(s=(n?i(r,e,s):i(s))||s);return n&&s&&Yr(r,e,s),s};var Ee=globalThis,Ne=Ee.ShadowRoot&&(Ee.ShadyCSS===void 0||Ee.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,tt=Symbol(),Rt=new WeakMap,Ce=class{constructor(r,e,n){if(this._$cssResult$=!0,n!==tt)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=r,this.t=e}get styleSheet(){let r=this.o,e=this.t;if(Ne&&r===void 0){let n=e!==void 0&&e.length===1;n&&(r=Rt.get(e)),r===void 0&&((this.o=r=new CSSStyleSheet).replaceSync(this.cssText),n&&Rt.set(e,r))}return r}toString(){return this.cssText}},At=t=>new Ce(typeof t=="string"?t:t+"",void 0,tt),w=(t,...r)=>{let e=t.length===1?t[0]:r.reduce((n,s,o)=>n+(i=>{if(i._$cssResult$===!0)return i.cssText;if(typeof i=="number")return i;throw Error("Value passed to 'css' function must be a 'css' function result: "+i+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(s)+t[o+1],t[0]);return new Ce(e,t,tt)},St=(t,r)=>{if(Ne)t.adoptedStyleSheets=r.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of r){let n=document.createElement("style"),s=Ee.litNonce;s!==void 0&&n.setAttribute("nonce",s),n.textContent=e.cssText,t.appendChild(n)}},rt=Ne?t=>t:t=>t instanceof CSSStyleSheet?(r=>{let e="";for(let n of r.cssRules)e+=n.cssText;return At(e)})(t):t;var{is:Xr,defineProperty:Zr,getOwnPropertyDescriptor:en,getOwnPropertyNames:tn,getOwnPropertySymbols:rn,getPrototypeOf:nn}=Object,Pe=globalThis,Ot=Pe.trustedTypes,sn=Ot?Ot.emptyScript:"",on=Pe.reactiveElementPolyfillSupport,ke=(t,r)=>t,_e={toAttribute(t,r){switch(r){case Boolean:t=t?sn:null;break;case Object:case Array:t=t==null?t:JSON.stringify(t)}return t},fromAttribute(t,r){let e=t;switch(r){case Boolean:e=t!==null;break;case Number:e=t===null?null:Number(t);break;case Object:case Array:try{e=JSON.parse(t)}catch{e=null}}return e}},je=(t,r)=>!Xr(t,r),Et={attribute:!0,type:String,converter:_e,reflect:!1,useDefault:!1,hasChanged:je};Symbol.metadata??=Symbol("metadata"),Pe.litPropertyMetadata??=new WeakMap;var W=class extends HTMLElement{static addInitializer(r){this._$Ei(),(this.l??=[]).push(r)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(r,e=Et){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(r)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(r,e),!e.noAccessor){let n=Symbol(),s=this.getPropertyDescriptor(r,n,e);s!==void 0&&Zr(this.prototype,r,s)}}static getPropertyDescriptor(r,e,n){let{get:s,set:o}=en(this.prototype,r)??{get(){return this[e]},set(i){this[e]=i}};return{get:s,set(i){let c=s?.call(this);o?.call(this,i),this.requestUpdate(r,c,n)},configurable:!0,enumerable:!0}}static getPropertyOptions(r){return this.elementProperties.get(r)??Et}static _$Ei(){if(this.hasOwnProperty(ke("elementProperties")))return;let r=nn(this);r.finalize(),r.l!==void 0&&(this.l=[...r.l]),this.elementProperties=new Map(r.elementProperties)}static finalize(){if(this.hasOwnProperty(ke("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(ke("properties"))){let e=this.properties,n=[...tn(e),...rn(e)];for(let s of n)this.createProperty(s,e[s])}let r=this[Symbol.metadata];if(r!==null){let e=litPropertyMetadata.get(r);if(e!==void 0)for(let[n,s]of e)this.elementProperties.set(n,s)}this._$Eh=new Map;for(let[e,n]of this.elementProperties){let s=this._$Eu(e,n);s!==void 0&&this._$Eh.set(s,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(r){let e=[];if(Array.isArray(r)){let n=new Set(r.flat(1/0).reverse());for(let s of n)e.unshift(rt(s))}else r!==void 0&&e.push(rt(r));return e}static _$Eu(r,e){let n=e.attribute;return n===!1?void 0:typeof n=="string"?n:typeof r=="string"?r.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(r=>this.enableUpdating=r),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(r=>r(this))}addController(r){(this._$EO??=new Set).add(r),this.renderRoot!==void 0&&this.isConnected&&r.hostConnected?.()}removeController(r){this._$EO?.delete(r)}_$E_(){let r=new Map,e=this.constructor.elementProperties;for(let n of e.keys())this.hasOwnProperty(n)&&(r.set(n,this[n]),delete this[n]);r.size>0&&(this._$Ep=r)}createRenderRoot(){let r=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return St(r,this.constructor.elementStyles),r}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(r=>r.hostConnected?.())}enableUpdating(r){}disconnectedCallback(){this._$EO?.forEach(r=>r.hostDisconnected?.())}attributeChangedCallback(r,e,n){this._$AK(r,n)}_$ET(r,e){let n=this.constructor.elementProperties.get(r),s=this.constructor._$Eu(r,n);if(s!==void 0&&n.reflect===!0){let o=(n.converter?.toAttribute!==void 0?n.converter:_e).toAttribute(e,n.type);this._$Em=r,o==null?this.removeAttribute(s):this.setAttribute(s,o),this._$Em=null}}_$AK(r,e){let n=this.constructor,s=n._$Eh.get(r);if(s!==void 0&&this._$Em!==s){let o=n.getPropertyOptions(s),i=typeof o.converter=="function"?{fromAttribute:o.converter}:o.converter?.fromAttribute!==void 0?o.converter:_e;this._$Em=s;let c=i.fromAttribute(e,o.type);this[s]=c??this._$Ej?.get(s)??c,this._$Em=null}}requestUpdate(r,e,n,s=!1,o){if(r!==void 0){let i=this.constructor;if(s===!1&&(o=this[r]),n??=i.getPropertyOptions(r),!((n.hasChanged??je)(o,e)||n.useDefault&&n.reflect&&o===this._$Ej?.get(r)&&!this.hasAttribute(i._$Eu(r,n))))return;this.C(r,e,n)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(r,e,{useDefault:n,reflect:s,wrapped:o},i){n&&!(this._$Ej??=new Map).has(r)&&(this._$Ej.set(r,i??e??this[r]),o!==!0||i!==void 0)||(this._$AL.has(r)||(this.hasUpdated||n||(e=void 0),this._$AL.set(r,e)),s===!0&&this._$Em!==r&&(this._$Eq??=new Set).add(r))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let r=this.scheduleUpdate();return r!=null&&await r,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[s,o]of this._$Ep)this[s]=o;this._$Ep=void 0}let n=this.constructor.elementProperties;if(n.size>0)for(let[s,o]of n){let{wrapped:i}=o,c=this[s];i!==!0||this._$AL.has(s)||c===void 0||this.C(s,void 0,o,c)}}let r=!1,e=this._$AL;try{r=this.shouldUpdate(e),r?(this.willUpdate(e),this._$EO?.forEach(n=>n.hostUpdate?.()),this.update(e)):this._$EM()}catch(n){throw r=!1,this._$EM(),n}r&&this._$AE(e)}willUpdate(r){}_$AE(r){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(r)),this.updated(r)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(r){return!0}update(r){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(r){}firstUpdated(r){}};W.elementStyles=[],W.shadowRootOptions={mode:"open"},W[ke("elementProperties")]=new Map,W[ke("finalized")]=new Map,on?.({ReactiveElement:W}),(Pe.reactiveElementVersions??=[]).push("2.1.2");var st=globalThis,Nt=t=>t,De=st.trustedTypes,Pt=De?De.createPolicy("lit-html",{createHTML:t=>t}):void 0,ot="$lit$",G=`lit$${Math.random().toFixed(9).slice(2)}$`,it="?"+G,an=`<${it}>`,ce=document,Re=()=>ce.createComment(""),Ae=t=>t===null||typeof t!="object"&&typeof t!="function",at=Array.isArray,Bt=t=>at(t)||typeof t?.[Symbol.iterator]=="function",nt=`[ 	
\f\r]`,Te=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,jt=/-->/g,Dt=/>/g,ae=RegExp(`>|${nt}(?:([^\\s"'>=/]+)(${nt}*=${nt}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),It=/'/g,Mt=/"/g,Ut=/^(?:script|style|textarea|title)$/i,lt=t=>(r,...e)=>({_$litType$:t,strings:r,values:e}),a=lt(1),ct=lt(2),Zn=lt(3),j=Symbol.for("lit-noChange"),d=Symbol.for("lit-nothing"),Lt=new WeakMap,le=ce.createTreeWalker(ce,129);function qt(t,r){if(!at(t)||!t.hasOwnProperty("raw"))throw Error("invalid template strings array");return Pt!==void 0?Pt.createHTML(r):r}var Ft=(t,r)=>{let e=t.length-1,n=[],s,o=r===2?"<svg>":r===3?"<math>":"",i=Te;for(let c=0;c<e;c++){let l=t[c],h,x,u=-1,b=0;for(;b<l.length&&(i.lastIndex=b,x=i.exec(l),x!==null);)b=i.lastIndex,i===Te?x[1]==="!--"?i=jt:x[1]!==void 0?i=Dt:x[2]!==void 0?(Ut.test(x[2])&&(s=RegExp("</"+x[2],"g")),i=ae):x[3]!==void 0&&(i=ae):i===ae?x[0]===">"?(i=s??Te,u=-1):x[1]===void 0?u=-2:(u=i.lastIndex-x[2].length,h=x[1],i=x[3]===void 0?ae:x[3]==='"'?Mt:It):i===Mt||i===It?i=ae:i===jt||i===Dt?i=Te:(i=ae,s=void 0);let k=i===ae&&t[c+1].startsWith("/>")?" ":"";o+=i===Te?l+an:u>=0?(n.push(h),l.slice(0,u)+ot+l.slice(u)+G+k):l+G+(u===-2?c:k)}return[qt(t,o+(t[e]||"<?>")+(r===2?"</svg>":r===3?"</math>":"")),n]},Se=class t{constructor({strings:r,_$litType$:e},n){let s;this.parts=[];let o=0,i=0,c=r.length-1,l=this.parts,[h,x]=Ft(r,e);if(this.el=t.createElement(h,n),le.currentNode=this.el.content,e===2||e===3){let u=this.el.content.firstChild;u.replaceWith(...u.childNodes)}for(;(s=le.nextNode())!==null&&l.length<c;){if(s.nodeType===1){if(s.hasAttributes())for(let u of s.getAttributeNames())if(u.endsWith(ot)){let b=x[i++],k=s.getAttribute(u).split(G),R=/([.?@])?(.*)/.exec(b);l.push({type:1,index:o,name:R[2],strings:k,ctor:R[1]==="."?Me:R[1]==="?"?Le:R[1]==="@"?Be:pe}),s.removeAttribute(u)}else u.startsWith(G)&&(l.push({type:6,index:o}),s.removeAttribute(u));if(Ut.test(s.tagName)){let u=s.textContent.split(G),b=u.length-1;if(b>0){s.textContent=De?De.emptyScript:"";for(let k=0;k<b;k++)s.append(u[k],Re()),le.nextNode(),l.push({type:2,index:++o});s.append(u[b],Re())}}}else if(s.nodeType===8)if(s.data===it)l.push({type:2,index:o});else{let u=-1;for(;(u=s.data.indexOf(G,u+1))!==-1;)l.push({type:7,index:o}),u+=G.length-1}o++}}static createElement(r,e){let n=ce.createElement("template");return n.innerHTML=r,n}};function de(t,r,e=t,n){if(r===j)return r;let s=n!==void 0?e._$Co?.[n]:e._$Cl,o=Ae(r)?void 0:r._$litDirective$;return s?.constructor!==o&&(s?._$AO?.(!1),o===void 0?s=void 0:(s=new o(t),s._$AT(t,e,n)),n!==void 0?(e._$Co??=[])[n]=s:e._$Cl=s),s!==void 0&&(r=de(t,s._$AS(t,r.values),s,n)),r}var Ie=class{constructor(r,e){this._$AV=[],this._$AN=void 0,this._$AD=r,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(r){let{el:{content:e},parts:n}=this._$AD,s=(r?.creationScope??ce).importNode(e,!0);le.currentNode=s;let o=le.nextNode(),i=0,c=0,l=n[0];for(;l!==void 0;){if(i===l.index){let h;l.type===2?h=new he(o,o.nextSibling,this,r):l.type===1?h=new l.ctor(o,l.name,l.strings,this,r):l.type===6&&(h=new Ue(o,this,r)),this._$AV.push(h),l=n[++c]}i!==l?.index&&(o=le.nextNode(),i++)}return le.currentNode=ce,s}p(r){let e=0;for(let n of this._$AV)n!==void 0&&(n.strings!==void 0?(n._$AI(r,n,e),e+=n.strings.length-2):n._$AI(r[e])),e++}},he=class t{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(r,e,n,s){this.type=2,this._$AH=d,this._$AN=void 0,this._$AA=r,this._$AB=e,this._$AM=n,this.options=s,this._$Cv=s?.isConnected??!0}get parentNode(){let r=this._$AA.parentNode,e=this._$AM;return e!==void 0&&r?.nodeType===11&&(r=e.parentNode),r}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(r,e=this){r=de(this,r,e),Ae(r)?r===d||r==null||r===""?(this._$AH!==d&&this._$AR(),this._$AH=d):r!==this._$AH&&r!==j&&this._(r):r._$litType$!==void 0?this.$(r):r.nodeType!==void 0?this.T(r):Bt(r)?this.k(r):this._(r)}O(r){return this._$AA.parentNode.insertBefore(r,this._$AB)}T(r){this._$AH!==r&&(this._$AR(),this._$AH=this.O(r))}_(r){this._$AH!==d&&Ae(this._$AH)?this._$AA.nextSibling.data=r:this.T(ce.createTextNode(r)),this._$AH=r}$(r){let{values:e,_$litType$:n}=r,s=typeof n=="number"?this._$AC(r):(n.el===void 0&&(n.el=Se.createElement(qt(n.h,n.h[0]),this.options)),n);if(this._$AH?._$AD===s)this._$AH.p(e);else{let o=new Ie(s,this),i=o.u(this.options);o.p(e),this.T(i),this._$AH=o}}_$AC(r){let e=Lt.get(r.strings);return e===void 0&&Lt.set(r.strings,e=new Se(r)),e}k(r){at(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,n,s=0;for(let o of r)s===e.length?e.push(n=new t(this.O(Re()),this.O(Re()),this,this.options)):n=e[s],n._$AI(o),s++;s<e.length&&(this._$AR(n&&n._$AB.nextSibling,s),e.length=s)}_$AR(r=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);r!==this._$AB;){let n=Nt(r).nextSibling;Nt(r).remove(),r=n}}setConnected(r){this._$AM===void 0&&(this._$Cv=r,this._$AP?.(r))}},pe=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(r,e,n,s,o){this.type=1,this._$AH=d,this._$AN=void 0,this.element=r,this.name=e,this._$AM=s,this.options=o,n.length>2||n[0]!==""||n[1]!==""?(this._$AH=Array(n.length-1).fill(new String),this.strings=n):this._$AH=d}_$AI(r,e=this,n,s){let o=this.strings,i=!1;if(o===void 0)r=de(this,r,e,0),i=!Ae(r)||r!==this._$AH&&r!==j,i&&(this._$AH=r);else{let c=r,l,h;for(r=o[0],l=0;l<o.length-1;l++)h=de(this,c[n+l],e,l),h===j&&(h=this._$AH[l]),i||=!Ae(h)||h!==this._$AH[l],h===d?r=d:r!==d&&(r+=(h??"")+o[l+1]),this._$AH[l]=h}i&&!s&&this.j(r)}j(r){r===d?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,r??"")}},Me=class extends pe{constructor(){super(...arguments),this.type=3}j(r){this.element[this.name]=r===d?void 0:r}},Le=class extends pe{constructor(){super(...arguments),this.type=4}j(r){this.element.toggleAttribute(this.name,!!r&&r!==d)}},Be=class extends pe{constructor(r,e,n,s,o){super(r,e,n,s,o),this.type=5}_$AI(r,e=this){if((r=de(this,r,e,0)??d)===j)return;let n=this._$AH,s=r===d&&n!==d||r.capture!==n.capture||r.once!==n.once||r.passive!==n.passive,o=r!==d&&(n===d||s);s&&this.element.removeEventListener(this.name,this,n),o&&this.element.addEventListener(this.name,this,r),this._$AH=r}handleEvent(r){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,r):this._$AH.handleEvent(r)}},Ue=class{constructor(r,e,n){this.element=r,this.type=6,this._$AN=void 0,this._$AM=e,this.options=n}get _$AU(){return this._$AM._$AU}_$AI(r){de(this,r)}},Ht={M:ot,P:G,A:it,C:1,L:Ft,R:Ie,D:Bt,V:de,I:he,H:pe,N:Le,U:Be,B:Me,F:Ue},ln=st.litHtmlPolyfillSupport;ln?.(Se,he),(st.litHtmlVersions??=[]).push("3.3.3");var zt=(t,r,e)=>{let n=e?.renderBefore??r,s=n._$litPart$;if(s===void 0){let o=e?.renderBefore??null;n._$litPart$=s=new he(r.insertBefore(Re(),o),o,void 0,e??{})}return s._$AI(t),s};var dt=globalThis,y=class extends W{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let r=super.createRenderRoot();return this.renderOptions.renderBefore??=r.firstChild,r}update(r){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(r),this._$Do=zt(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return j}};y._$litElement$=!0,y.finalized=!0,dt.litElementHydrateSupport?.({LitElement:y});var cn=dt.litElementPolyfillSupport;cn?.({LitElement:y});(dt.litElementVersions??=[]).push("4.2.2");var $=t=>(r,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(t,r)}):customElements.define(t,r)};var dn={attribute:!0,type:String,converter:_e,reflect:!1,hasChanged:je},pn=(t=dn,r,e)=>{let{kind:n,metadata:s}=e,o=globalThis.litPropertyMetadata.get(s);if(o===void 0&&globalThis.litPropertyMetadata.set(s,o=new Map),n==="setter"&&((t=Object.create(t)).wrapped=!0),o.set(e.name,t),n==="accessor"){let{name:i}=e;return{set(c){let l=r.get.call(this);r.set.call(this,c),this.requestUpdate(i,l,t,!0,c)},init(c){return c!==void 0&&this.C(i,void 0,t,c),c}}}if(n==="setter"){let{name:i}=e;return function(c){let l=this[i];r.call(this,c),this.requestUpdate(i,l,t,!0,c)}}throw Error("Unsupported decorator location: "+n)};function g(t){return(r,e)=>typeof e=="object"?pn(t,r,e):((n,s,o)=>{let i=s.hasOwnProperty(o);return s.constructor.createProperty(o,n),i?Object.getOwnPropertyDescriptor(s,o):void 0})(t,r,e)}function v(t){return g({...t,state:!0,attribute:!1})}var ue=(t,r,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof r!="object"&&Object.defineProperty(t,r,e),e);function Jt(t,r){return(e,n,s)=>{let o=i=>i.renderRoot?.querySelector(t)??null;if(r){let{get:i,set:c}=typeof n=="object"?e:s??(()=>{let l=Symbol();return{get(){return this[l]},set(h){this[l]=h}}})();return ue(e,n,{get(){let l=i.call(this);return l===void 0&&(l=o(this),(l!==null||this.hasUpdated)&&c.call(this,l)),l}})}return ue(e,n,{get(){return o(this)}})}}var C=w`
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
`,Z=w`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var me=class extends y{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};me.styles=[C,Z,w`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],p([g()],me.prototype,"text",2),p([g({type:Boolean,reflect:!0,attribute:"on-sidebar"})],me.prototype,"onSidebar",2),me=p([$("erpl-section-label")],me);var ee=class extends Event{constructor(r,e,n,s){super("context-request",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e,this.callback=n,this.subscribe=s??!1}};var fe=class{constructor(r,e,n,s){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(o,i)=>{this.unsubscribe&&(this.unsubscribe!==i&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=o,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(o,i)),this.unsubscribe=i},this.host=r,e.context!==void 0){let o=e;this.context=o.context,this.callback=o.callback,this.subscribe=o.subscribe??!1}else this.context=e,this.callback=n,this.subscribe=s??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new ee(this.context,this.host,this.t,this.subscribe))}};var qe=class{get value(){return this.o}set value(r){this.setValue(r)}setValue(r,e=!1){let n=e||!Object.is(r,this.o);this.o=r,n&&this.updateObservers()}constructor(r){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:n}]of this.subscriptions)e(this.o,n)},r!==void 0&&(this.value=r)}addCallback(r,e,n){if(!n)return void r(this.value);this.subscriptions.has(r)||this.subscriptions.set(r,{disposer:()=>{this.subscriptions.delete(r)},consumerHost:e});let{disposer:s}=this.subscriptions.get(r);r(this.value,s)}clearCallbacks(){this.subscriptions.clear()}};var pt=class extends Event{constructor(r,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e}},ge=class extends qe{constructor(r,e,n){super(e.context!==void 0?e.initialValue:n),this.onContextRequest=s=>{if(s.context!==this.context)return;let o=s.contextTarget??s.composedPath()[0];o!==this.host&&(s.stopPropagation(),this.addCallback(s.callback,o,s.subscribe))},this.onProviderRequest=s=>{if(s.context!==this.context||(s.contextTarget??s.composedPath()[0])===this.host)return;let o=new Set;for(let[i,{consumerHost:c}]of this.subscriptions)o.has(i)||(o.add(i),c.dispatchEvent(new ee(this.context,c,i,!0)));s.stopPropagation()},this.host=r,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new pt(this.context,this.host))}};function ut({context:t}){return(r,e)=>{let n=new WeakMap;if(typeof e=="object")return{get(){return r.get.call(this)},set(s){return n.get(this).setValue(s),r.set.call(this,s)},init(s){return n.set(this,new ge(this,{context:t,initialValue:s})),s}};{r.constructor.addInitializer((i=>{n.set(i,new ge(i,{context:t}))}));let s=Object.getOwnPropertyDescriptor(r,e),o;if(s===void 0){let i=new WeakMap;o={get(){return i.get(this)},set(c){n.get(this).setValue(c),i.set(this,c)},configurable:!0,enumerable:!0}}else{let i=s.set;o={...s,set(c){n.get(this).setValue(c),i?.call(this,c)}}}return void Object.defineProperty(r,e,o)}}}function A({context:t,subscribe:r}){return(e,n)=>{typeof n=="object"?n.addInitializer((function(){new fe(this,{context:t,callback:s=>{e.set.call(this,s)},subscribe:r})})):e.constructor.addInitializer((s=>{new fe(s,{context:t,callback:o=>{s[n]=o},subscribe:r})}))}}var te=["used-by","depends-on","downstream","drivers"],mt={name:"discover"};function mn(t){let[r="",e=""]=t.split("?",2),n=new URLSearchParams(e),s;try{s=r.split("/").filter(Boolean).map(decodeURIComponent)}catch{return mt}let[o,i,c]=s;if(s.length===0){let l=n.get("domain");return l?{name:"discover",domain:l}:mt}if(o==="admin"&&s.length===2&&(i==="sync"||i==="feed"))return{name:i};if(o==="curate"&&i&&s.length===2)return{name:"curate",id:i};if(o==="entity"&&i&&s.length===2)return{name:"entity",id:i};if(o==="entity"&&i&&s.length===3&&c==="relate"){let l=te.find(h=>h===n.get("lens"));return l?{name:"relate",id:i,lens:l}:{name:"relate",id:i}}return mt}function D(t){switch(t.name){case"discover":return t.domain?`/?${new URLSearchParams({domain:t.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(t.id)}`;case"relate":return`/entity/${encodeURIComponent(t.id)}/relate${t.lens?`?lens=${t.lens}`:""}`;case"curate":return`/curate/${encodeURIComponent(t.id)}`;case"sync":return"/admin/sync";case"feed":return"/admin/feed"}}var Fe=class{constructor(r=window){this.win=r;this.listeners=new Set;this.onPopState=()=>this.show(this.address());this.current=this.address(),r.addEventListener("popstate",this.onPopState)}get route(){return this.current}navigate(r,{replace:e=!1}={}){this.win.history[e?"replaceState":"pushState"](null,"",D(r)),this.show(r)}subscribe(r){return this.listeners.add(r),()=>this.listeners.delete(r)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return mn(this.win.location.pathname+this.win.location.search)}show(r){this.current=r;for(let e of this.listeners)e(r)}};var ht="erpl-navigate";function H(t,r){t.dispatchEvent(new CustomEvent(ht,{detail:{route:r},bubbles:!0,composed:!0}))}function I(t,r,e){r.button!==0||r.metaKey||r.ctrlKey||r.shiftKey||r.altKey||(r.preventDefault(),H(t,e))}var _=Symbol.for("erpl-adt-transport");var hn=["ABAP","DDIC","CDS","BW"],fn=t=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${ct`<path d=${t} />`}</svg>`,ft={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},z=class extends y{constructor(){super(...arguments);this.route={name:"discover"};this.failure=""}updated(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.stats=void 0,this.types=void 0,this.failure="",!!e)try{let[n,s]=await Promise.all([e.stats(),e.objectTypes()]);if(e!==this.transport)return;this.stats=n,this.types=s}catch(n){if(e!==this.transport)return;this.failure=n instanceof Error?n.message:String(n)}}render(){let{route:e,stats:n}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${ct`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:ft.discover,current:e.name==="entity"||e.name==="discover"&&!e.domain,count:n?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:ft.sync,current:e.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:ft.feed,current:e.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${hn.map(s=>{let o=this.count(s);return this.link({name:"discover",domain:s},s,{current:e.name==="discover"&&e.domain===s,count:o,empty:o===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(n=>n.domain===e).reduce((n,s)=>n+s.count,0)}link(e,n,s){return a`<a
      href=${D(e)}
      class=${s.empty?"empty":""}
      aria-current=${s.current?"page":d}
      @click=${o=>I(this,o,e)}
    >
      ${s.icon?fn(s.icon):d}
      <span class="label">${n}</span>
      ${s.count===void 0?d:a`<span class="count">${s.count}</span>`}
      ${s.extra??d}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return d;let n=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${n} title=${n}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return d;let{schemaVersion:e,cacheSyncedAt:n}=this.stats,s=[e?`schema v${e}`:"",n?`synced ${n.slice(11,16)}`:""].filter(Boolean);return s.length===0?d:a`<footer title=${n??d}>${s.join(" · ")}</footer>`}};z.styles=[C,w`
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
    `],p([A({context:_,subscribe:!0}),g({attribute:!1})],z.prototype,"transport",2),p([g({attribute:!1})],z.prototype,"route",2),p([v()],z.prototype,"stats",2),p([v()],z.prototype,"types",2),p([v()],z.prototype,"failure",2),z=p([$("erpl-sidebar")],z);var Y={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},ve=t=>(...r)=>({_$litDirective$:t,values:r}),re=class{constructor(r){}get _$AU(){return this._$AM._$AU}_$AT(r,e,n){this._$Ct=r,this._$AM=e,this._$Ci=n}_$AS(r,e){return this.update(r,e)}update(r,e){return this.render(...e)}};var{I:gn}=Ht,Kt=t=>t;var Wt=t=>t.strings===void 0,Vt=()=>document.createComment(""),be=(t,r,e)=>{let n=t._$AA.parentNode,s=r===void 0?t._$AB:r._$AA;if(e===void 0){let o=n.insertBefore(Vt(),s),i=n.insertBefore(Vt(),s);e=new gn(o,i,t,t.options)}else{let o=e._$AB.nextSibling,i=e._$AM,c=i!==t;if(c){let l;e._$AQ?.(t),e._$AM=t,e._$AP!==void 0&&(l=t._$AU)!==i._$AU&&e._$AP(l)}if(o!==s||c){let l=e._$AA;for(;l!==o;){let h=Kt(l).nextSibling;Kt(n).insertBefore(l,s),l=h}}}return e},ne=(t,r,e=t)=>(t._$AI(r,e),t),vn={},ye=(t,r=vn)=>t._$AH=r,Gt=t=>t._$AH,He=t=>{t._$AR(),t._$AA.remove()};var gt=ve(class extends re{constructor(t){if(super(t),t.type!==Y.PROPERTY&&t.type!==Y.ATTRIBUTE&&t.type!==Y.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!Wt(t))throw Error("`live` bindings can only contain a single expression")}render(t){return t}update(t,[r]){if(r===j||r===d)return r;let e=t.element,n=t.name;if(t.type===Y.PROPERTY){if(r===e[n])return j}else if(t.type===Y.BOOLEAN_ATTRIBUTE){if(!!r===e.hasAttribute(n))return j}else if(t.type===Y.ATTRIBUTE&&e.getAttribute(n)===r+"")return j;return ye(t),r}});var se=class extends y{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:d}
      </div>
      <slot name="actions"></slot>
    </div>`}};se.styles=[C,w`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],p([g()],se.prototype,"title",2),p([g()],se.prototype,"subtitle",2),p([g({type:Boolean,reflect:!0})],se.prototype,"entity",2),se=p([$("erpl-page-header")],se);var xe=class extends y{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};xe.styles=[C,w`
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
    `],p([g({reflect:!0})],xe.prototype,"kind",2),xe=p([$("erpl-pill")],xe);var vt=["Public","Internal","Confidential"],bn=["definition","owner","lob","confidentiality"],yn=t=>vt.find(r=>r.toLowerCase()===t.toLowerCase())??t,xn=t=>({definition:t.bizDefinition??"",owner:t.bizOwner??"",lob:t.bizLob??"",confidentiality:yn(t.bizConfidentiality??"")}),Yt=t=>t instanceof Error?t.message:String(t),B=class extends y{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error=""}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:n}=this;if(this.entity=void 0,this.saving=!1,this.error="",!e||!n)return;let s=()=>e===this.transport&&n===this.entityId;try{let o=await e.getEntity(n);if(!s())return;o&&(this.initial=this.draft=xn(o)),this.entity=o}catch(o){s()&&(this.error=Yt(o))}}changes(){let e={};for(let n of bn){let s=this.draft[n].trim();s!==this.initial[n].trim()&&(e[n]=s)}return e}back(){H(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:n,entityId:s}=this,o=this.changes();if(!(!n||this.saving||Object.keys(o).length===0)){this.saving=!0,this.error="";try{await n.annotate(s,o),s===this.entityId&&this.back()}catch(i){s===this.entityId&&(this.error=`Save failed: ${Yt(i)}`)}finally{s===this.entityId&&(this.saving=!1)}}}edit(e){return n=>{this.draft={...this.draft,[e]:n.target.value}}}line(e,n){return a`<div>
      <label for=${e}>${n}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${gt(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,n=["",...vt,...e&&!vt.includes(e)?[e]:[]];return a`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit("confidentiality")}>
        ${n.map(s=>a`<option value=${s}>${s||"(unset)"}</option>`)}
      </select>
    </div>`}renderForm(){let e=Object.keys(this.changes()).length>0;return a`<form @submit=${this.save}>
      <div class="panel">
        <div>
          <label for="definition">Definition</label>
          <textarea
            id="definition"
            name="definition"
            rows="4"
            .value=${gt(this.draft.definition)}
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
    `}};B.styles=[C,w`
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
    `],p([g({attribute:"entity-id"})],B.prototype,"entityId",2),p([A({context:_,subscribe:!0}),g({attribute:!1})],B.prototype,"transport",2),p([v()],B.prototype,"entity",2),p([v()],B.prototype,"initial",2),p([v()],B.prototype,"draft",2),p([v()],B.prototype,"saving",2),p([v()],B.prototype,"error",2),B=p([$("erpl-curate")],B);var ze=ve(class extends re{constructor(){super(...arguments),this.key=d}render(t,r){return this.key=t,r}update(t,[r,e]){return r!==this.key&&(ye(t),this.key=r),e}});var Qt=(t,r,e)=>{let n=new Map;for(let s=r;s<=e;s++)n.set(t[s],s);return n},Xt=ve(class extends re{constructor(t){if(super(t),t.type!==Y.CHILD)throw Error("repeat() can only be used in text expressions")}dt(t,r,e){let n;e===void 0?e=r:r!==void 0&&(n=r);let s=[],o=[],i=0;for(let c of t)s[i]=n?n(c,i):i,o[i]=e(c,i),i++;return{values:o,keys:s}}render(t,r,e){return this.dt(t,r,e).values}update(t,[r,e,n]){let s=Gt(t),{values:o,keys:i}=this.dt(r,e,n);if(!Array.isArray(s))return this.ut=i,o;let c=this.ut??=[],l=[],h,x,u=0,b=s.length-1,k=0,R=o.length-1;for(;u<=b&&k<=R;)if(s[u]===null)u++;else if(s[b]===null)b--;else if(c[u]===i[k])l[k]=ne(s[u],o[k]),u++,k++;else if(c[b]===i[R])l[R]=ne(s[b],o[R]),b--,R--;else if(c[u]===i[R])l[R]=ne(s[u],o[R]),be(t,l[R+1],s[u]),u++,R--;else if(c[b]===i[k])l[k]=ne(s[b],o[k]),be(t,s[u],s[b]),b--,k++;else if(h===void 0&&(h=Qt(i,k,R),x=Qt(c,u,b)),h.has(c[u]))if(h.has(c[b])){let V=x.get(i[k]),et=V!==void 0?s[V]:null;if(et===null){let Tt=be(t,s[u]);ne(Tt,o[k]),l[k]=Tt}else l[k]=ne(et,o[k]),be(t,s[u],et),s[V]=null;k++}else He(s[b]),b--;else He(s[u]),u++;for(;k<=R;){let V=be(t,l[R+1]);ne(V,o[k]),l[k++]=V}for(;u<=b;){let V=s[u++];V!==null&&He(V)}return this.ut=i,ye(t,l),j}});var J=class extends y{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let n=new Set(this.open);n.delete(e)||n.add(e),this.open=n}cells(e,n=""){return e.map((s,o)=>a`<div class="cell ${n}" style="flex-grow:${this.columns?.[o]??1}">${s}</div>`)}renderRow(e,n,s){let o=e.detail!==void 0&&e.detail!==null,i=o&&this.open.has(n),c=o?()=>this.toggle(n):e.onClick,l=h=>{h.target!==h.currentTarget||h.key!=="Enter"&&h.key!==" "||(h.preventDefault(),c?.())};return a`<div class="item">
      <div
        class="line row"
        role=${c?"button":d}
        tabindex=${c?"0":d}
        aria-expanded=${o?String(i):d}
        @click=${c??d}
        @keydown=${c?l:d}
      >
        ${s?a`<span class="chevron" aria-hidden="true">${o?i?"▾":"▸":""}</span>`:d}
        ${this.cells(e.cells)}
      </div>
      ${i?a`<div class="detail">${e.detail}</div>`:d}
    </div>`}render(){let e=this.rows.some(n=>n.detail!==void 0&&n.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${e?a`<span class="chevron"></span>`:d}
            ${this.cells(this.header.map(n=>n.toUpperCase()),"caps")}
          </div>`:d}
      ${Xt(this.rows,(n,s)=>n.id??`#${s}`,(n,s)=>this.renderRow(n,n.id??`#${s}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:d}
    `}};J.styles=[C,Z,w`
      .line { display: flex; align-items: center; gap: var(--space-sm); min-height: 30px; padding: 5px 0; }
      .cell { flex-basis: 0; min-width: 0; overflow-wrap: anywhere; }
      .chevron { width: 12px; flex: none; color: var(--ink-subtle); }
      .head { border-bottom: 1px solid var(--line); }
      .item + .item { border-top: 1px solid var(--line); }
      .row[tabindex] { cursor: pointer; }
      .row[tabindex]:hover { background: var(--inset-bg); }
      .detail { background: var(--inset-bg); padding: var(--space-xs) var(--space-sm) var(--space-xs) 24px; }
      .empty { padding: var(--space-xs) 0; color: var(--ink-subtle); }
    `],p([g({attribute:!1})],J.prototype,"header",2),p([g({attribute:!1})],J.prototype,"rows",2),p([g({attribute:!1})],J.prototype,"columns",2),p([g({attribute:"empty-text"})],J.prototype,"emptyText",2),p([v()],J.prototype,"open",2),J=p([$("erpl-divided-table")],J);var we=class extends y{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(e=>a`<dt class="muted">${e.label}</dt><dd class=${e.mono?"mono":""}>${e.value??""}</dd>`)}
    </dl>`}};we.styles=[C,w`
      dl { display: grid; grid-template-columns: var(--kv-key-width, 160px) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
    `],p([g({attribute:!1})],we.prototype,"entries",2),we=p([$("erpl-kv-table")],we);function Je(t,r){return t===null?null:t?r?`Yes (${r})`:"Yes":"No"}function bt(t){return t.constant!==null?`constant '${t.constant}'`:t.source??(t.isNull?"null":"")}function Zt(t){let r=Array.from({length:Math.max(t.leftFields.length,t.rightFields.length)},(n,s)=>`${t.leftFields[s]??"?"} = ${t.rightFields[s]??"?"}`).join(", "),e=Object.entries(t.properties).map(([n,s])=>`${n} ${s}`);return[r,...e].filter(Boolean).join(" · ")}function yt(t,r){return t?r?a`${t} (${r})`:t:null}function er(t,r){return[t.formula,t.constant!==null?`constant '${t.constant}'`:null,t.lookupObject!==null?a`${["lookup",t.lookupType].filter(Boolean).join(" ")} ${r(t.lookupObject)}`:null,[t.routineClass,t.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((n,s)=>a`${s?" · ":""}${n}`)}function tr(t){return[t.kind,[t.className,t.method].filter(Boolean).join("=>"),t.field].filter(Boolean).join(" · ")}var Ke=()=>({refs:new Map,inputs:new Map});async function rr(t){let r=await t(),e=[...r.edges];for(;r.nextCursor!==null;)r=await t(r.nextCursor),e.push(...r.edges);return e}async function nr(t,r){let e=Ke(),{id:n,bw:s}=r;if(!s||!(s.infoObject||s.hcpr||s.trfn))return e;let o=async()=>{let c=await rr(l=>t.edgesFrom(n,{maxResults:500,cursor:l}));for(let l of c)l.resolution==="resolved"&&l.toTechnicalName&&e.refs.set(l.toTechnicalName,l.toId)},i=async()=>{let c=await rr(l=>t.whereUsed(n,{maxResults:500,cursor:l}));for(let l of c)l.kind==="hcpr_input"&&l.fromTechnicalName&&e.inputs.set(l.fromTechnicalName,l.fromId)};return await Promise.allSettled([o(),s.hcpr?i():Promise.resolve()]),e}var wn=200,$n={NAV:"navigation",DIS:"display"},xt=t=>t.filter(r=>r.value!==null&&r.value!==void 0&&r.value!==""),K=class extends y{constructor(){super(...arguments);this.references=Ke();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:n}=this;if(this.references=Ke(),!e||!n)return;let s=await nr(n,e);e===this.entity&&n===this.transport&&(this.references=s)}name(e,n=this.references.refs){if(!e)return e;let s=n.get(e);if(!s)return e;let o={name:"entity",id:s};return a`<a href=${D(o)} @click=${i=>I(this,i,o)}>${e}</a>`}block(e,n,s){return a`<section data-block=${e}>
      <erpl-section-label .text=${n}></erpl-section-label>
      ${s}
    </section>`}unread(e){if(e.schemaComplete)return d;let n=Math.max(e.unknownPartsTotal,e.unknownParts.length),s=n?`${n} ${n===1?"part":"parts"} not read`:"Some parts not read",o=n-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${s} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul class="mono">${e.unknownParts.map(i=>a`<li>${i}</li>`)}</ul>
            ${o>0?a`<p class="meta">… and ${o} more</p>`:d}`:d}
    </div>`}infoObject(e){let n=e.stockCoverage,s=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),o=(h,x)=>({label:h,value:x&&this.name(x),mono:!0}),i=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:o("Reference characteristic",e.exceptionRefIobj),c=xt([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},i,o("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},o("Inflow",e.inflowIobj),o("Outflow",e.outflowIobj),o("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:n?.periods},{label:"Stock coverage calculation",value:n?.calculationType},o("Stock key figure",n?.stockKeyfigure??null),o("Demand key figure",n?.demandKeyfigure??null),{label:"Time granularity",value:n?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((h,x)=>a`${x?", ":""}${this.name(h)}`):null,mono:!0},{label:"Master data",value:Je(e.hasMasterData)},{label:"Texts",value:Je(e.hasTexts,s)},{label:"Hierarchies",value:Je(e.hasHierarchies,e.hierarchyTimeDependency)}]),l=e.attributes.map(h=>({id:h.name,cells:[a`<span class="mono">${this.name(h.name)}</span>`,[h.type&&($n[h.type]??h.type),h.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${h.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${c}></erpl-kv-table>`)}
      ${l.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${l}
          ></erpl-divided-table>`):d}
    `}nodes(e){let n=[...e.nodes];for(let{node:s}of e.inputs)n.some(o=>o.name===s)||n.push({name:s,type:null,isDefault:!1,joins:[]});return n.map(s=>{let o=e.inputs.filter(i=>i.node===s.name).map(i=>({id:i.input,cells:[a`<span class="mono">${this.name(i.provider??i.input,this.references.inputs)}</span>`,i.providerType,a`<span class="mono">${i.alias}</span>`,String(e.mappings.filter(c=>c.node===s.name&&c.input===i.input).length)]}));return this.block(`node-${s.name}`,`${s.type??"node"} ${s.name}`,a`
        ${s.joins.map(i=>a`<p class="join mono">Join: ${Zt(i)}</p>`)}
        ${o.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${o}
            ></erpl-divided-table>`:d}
      `)})}mappings(e){if(!e.mappings.length)return d;let n=this.filter.trim().toLowerCase(),s=n?e.mappings.filter(l=>[l.target,bt(l),l.input,l.node].some(h=>h.toLowerCase().includes(n))):e.mappings,o=new Set(e.mappings.map(l=>l.node)).size>1,i=s.slice(0,wn).map(l=>({id:`${l.node}/${l.input}/${l.target}`,cells:[a`<span class="mono">${this.name(l.target)}</span>`,a`<span class="mono">← ${bt(l)}</span>`,a`<span class="mono muted">${l.input}</span>`,...o?[a`<span class="mono muted">${l.node}</span>`]:[]]})),c=s.length-i.length;return this.block("mappings","Mappings",a`
      <input
        type="search"
        aria-label="Filter mappings"
        placeholder="Filter ${e.mappings.length} mappings by field or input"
        .value=${this.filter}
        @input=${l=>this.filter=l.target.value}
      />
      <erpl-divided-table
        .header=${["Target","Source","Input",...o?["Node"]:[]]}
        .rows=${i}
        empty-text="No mapping matches"
      ></erpl-divided-table>
      ${c>0?a`<p class="meta">${c} more — narrow the filter.</p>`:d}
    `)}transformation(e){let n=xt([{label:"Source",value:yt(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:yt(this.name(e.targetName),e.targetType),mono:!0}]),s=e.rules.map((i,c)=>({id:`rule-${c}`,cells:[a`<span class="mono">${i.targetFields.join(", ")}</span>`,a`<span class="mono">${i.sourceFields.join(", ")}</span>`,i.kind??i.ruleType,a`<span class="mono">${er(i,l=>this.name(l))}</span>`]})),o=e.routines.map((i,c)=>({id:`routine-${c}`,cells:[a`<span class="mono">${tr(i)}</span>`],detail:i.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${i.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`)}
      ${s.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${s}
          ></erpl-divided-table>`):d}
      ${o.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${o}></erpl-divided-table>`):d}
    `}other(e){if(e.infoObject||e.adso||e.hcpr||e.trfn)return d;let n=Object.keys(e.raw).filter(s=>s!=="schema_complete"&&!s.startsWith("unknown_parts"));return n.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${n.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):d}render(){let e=this.entity?.bw;if(!e)return d;let n=e.adso?xt([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[];return a`
      ${this.unread(e)}
      ${e.infoObject?this.infoObject(e.infoObject):d}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`):d}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:d}
      ${e.trfn?this.transformation(e.trfn):d}
      ${this.other(e)}
    `}};K.styles=[C,w`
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
    `],p([g({attribute:!1})],K.prototype,"entity",2),p([A({context:_,subscribe:!0}),g({attribute:!1})],K.prototype,"transport",2),p([v()],K.prototype,"references",2),p([v()],K.prototype,"filter",2),p([v()],K.prototype,"showUnread",2),K=p([$("erpl-bw-section")],K);var N=t=>typeof t=="object"&&t!==null&&!Array.isArray(t),M=t=>N(t)?t:null,S=t=>Array.isArray(t)?t.filter(N):[],m=t=>typeof t=="string"?t:null;function f(t){return typeof t=="string"?t===""?null:t:typeof t=="number"||typeof t=="boolean"?String(t):null}var Q=t=>Array.isArray(t)?t.map(f).filter(r=>r!==null):[],T=t=>typeof t=="number"?Math.trunc(t):null,O=t=>typeof t=="boolean"?t:null;function Ve(t,r){let e=s=>Date.UTC(s.getFullYear(),s.getMonth(),s.getDate()),n=Math.round((e(r)-e(t))/864e5);return n===0?"today":n===1?"yesterday":n>1&&n<=7?`${n} days ago`:new Date(e(t)).toISOString().slice(0,10)}function sr(t){return["changed","added","removed","unchanged"].filter(e=>(t[e]??0)>0).map(e=>`${t[e]} ${e}`).join(" · ")||"No changes"}var Cn={uses:"uses",uses_iobj:"uses",unit_of:"Unit",exception_ref:"Exception aggregation reference",hcpr_input:"Input",reference:"Reference characteristic",noncumulative_flow:"Non-cumulative flow",trfn_lookup:"Lookup",lineage:"Data flow",xref:"Cross-reference","elem-provider":"Query provider",fk:"Foreign key"};function We(t){let r=t.replace(/[_-]+/g," ");return Cn[t]??r.charAt(0).toUpperCase()+r.slice(1)}var kn=7;function ir(t){if(!t)return null;let r=new Date(t.replace(" ","T"));return Number.isNaN(r.getTime())?null:r}function ar(t,r){let e=ir(t.extractedAt);return[t.domain,t.objectType,t.technicalName,e&&`extracted ${Ve(e,r)}`].filter(Boolean).join(" · ")}function lr(t,r){if(t.bw&&(!t.bw.schemaComplete||t.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(t.isCurated)return{kind:"success",label:"Curated"};let e=ir(t.extractedAt),n=s=>Date.UTC(s.getFullYear(),s.getMonth(),s.getDate());return e&&(n(r)-n(e))/864e5>kn?{kind:"neutral",label:"Stale"}:null}var _n=["Public","Internal","Confidential"];function Tn(t){return _n.find(e=>e.toLowerCase()===t?.toLowerCase())??t}var cr=t=>t.filter(r=>!!r.value);function dr(t){return cr([{label:"Definition",value:t.bizDefinition},{label:"Owner",value:t.bizOwner},{label:"Line of business",value:t.bizLob},{label:"Confidentiality",value:Tn(t.bizConfidentiality)},{label:"Curated by",value:t.bizCuratedBy},{label:"Curated at",value:t.bizCuratedAt?.slice(0,16)}])}function pr(t){if(!t.dataType)return"";let r=t.notes?.precision,e=t.length??(typeof r=="number"?r:null);return e===null?t.dataType:`${t.dataType}(${t.decimals?`${e},${t.decimals}`:e})`}function Rn(t){return N(t)?[[t.low,t.high].filter(e=>e!==void 0&&e!=="").join(" – "),t.text].filter(Boolean).join(" "):String(t)}var An=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function Sn(t){return t.annotations?t.annotations.map(String):Object.entries(t.notes??{}).filter(([r,e])=>!An.has(r)&&!(r==="info_object"&&e===t.name)).map(([r,e])=>`${r}: ${typeof e=="object"?JSON.stringify(e):e}`)}var or=t=>t.length?a`${t.map(r=>a`<div>${r}</div>`)}`:null;function ur(t){return cr([{label:"Check table",value:t.checkTable,mono:!0},{label:"Fixed values",value:or((t.fixedValues??[]).map(Rn))},{label:"Aggregation",value:t.aggregation},{label:"Unit",value:t.unit,mono:!0},{label:"Exception aggregation",value:t.exceptionAggregation},{label:"Non-cumulative",value:t.nonCumulative?"Yes":null},{label:"Formula",value:t.formula,mono:!0},{label:"Source expression",value:t.sourceExpression,mono:!0},{label:"Annotations",value:or(Sn(t)),mono:!0}])}var U=class extends y{constructor(){super(...arguments);this.entityId="";this.readOnly=!1;this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let n=this.renderRoot.querySelector(".more");n&&!e.composedPath().includes(n)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let n=await this.transport.getEntity(this.entityId);e===this.request&&(this.entity=n)}catch(n){e===this.request&&(this.failure=n instanceof Error?n.message:String(n))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,n){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,H(this,n)}}>${e}</button>`}link(e,n,s=""){return a`<a class=${s} href=${D(e)}
      @click=${o=>I(this,o,e)}>${n}</a>`}renderHeader(e,n){let s=lr(e,n);return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}>
        ${s?a`<erpl-pill slot="pill" kind=${s.kind}>${s.label}</erpl-pill>`:d}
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
      <div class="subtitle mono">${ar(e,n)}</div>
    </header>`}renderContext(e){let n=dr(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${n.length?a`<erpl-kv-table .entries=${n}></erpl-kv-table>`:a`<p class="muted">Not curated yet${this.readOnly?d:a` · ${this.link({name:"curate",id:e.id},"Add business context")}`}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return d;let n=e.fields.map(s=>{let o=ur(s);return{id:s.name,cells:[a`<span class="mono">${s.name}</span>${s.isKey?a` <span class="meta">key</span>`:d}`,s.role?.replace(/_/g," ")??"",a`<span class="mono">${pr(s)}</span>`,s.description??""],detail:o.length?a`<erpl-kv-table .entries=${o}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${ze(e.id,a`<erpl-divided-table .header=${["Name","Role","Type","Description"]}
          .columns=${[3,2,2,4]} .rows=${n}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.entity;if(e===void 0)return a`<p class="note">Loading…</p>`;if(e===null)return a`<p class="note">This entity is not in the catalog.</p>`;let n=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(e,n)} ${this.renderContext(e)}
      ${e.bw?a`<erpl-bw-section .entity=${e} .transport=${this.transport}></erpl-bw-section>`:d}
      ${this.renderFields(e)}
    </div>`}};U.styles=[C,w`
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
    `],p([g({attribute:"entity-id"})],U.prototype,"entityId",2),p([A({context:_,subscribe:!0}),g({attribute:!1})],U.prototype,"transport",2),p([g({attribute:"read-only",type:Boolean})],U.prototype,"readOnly",2),p([g({attribute:!1})],U.prototype,"now",2),p([v()],U.prototype,"entity",2),p([v()],U.prototype,"failure",2),p([v()],U.prototype,"menuOpen",2),U=p([$("erpl-entity-page")],U);var On=new Set(["hcpr_input","lineage","field_mapping","xref","elem-provider"]);function wt(t){return On.has(t.kind)||t.kind==="uses"&&t.fromObjectType!=="FUGR/FF"}var Oe=t=>wt(t)?0:1;function Ge(t,r,e){let n=t==="depends-on";return[...r.filter(s=>wt(s)!==n).map(s=>({edge:s,side:"to"})),...e.filter(s=>wt(s)===n).map(s=>({edge:s,side:"from"}))]}function mr(t){let r=e=>m(e)?.slice(0,16);return[{label:"System",value:m(t.system_sid)},{label:t.domain==="BW"?"InfoArea":"Package",value:m(t.package_or_infoarea)},{label:"Changed by",value:m(t.changed_by)},{label:"Changed at",value:r(t.changed_at)},{label:"Extracted",value:r(t.extracted_at)}].filter(e=>!!e.value)}async function $t(t){let r=await t(),e=[...r.edges];for(;r.nextCursor!==null;)r=await t(r.nextCursor),e.push(...r.edges);return e}var hr=(t,r)=>t.name<r.name?-1:t.name>r.name?1:t.what<r.what?-1:t.what>r.what?1:0;function fr(t,r,e){let n=r==="from"?t.fromId:t.toId,s=r==="from"?t.fromTechnicalName:t.toTechnicalName,o=r==="from"?t.fromDisplayName:t.toDisplayName;return{id:s===null?null:n,name:s??n,what:e,title:s===null?"Not in the catalog":o&&o!==s?o:void 0,unsure:s===null}}function gr(t){return[...new Map(t.map(({edge:e,side:n})=>[`${n==="from"?e.fromId:e.toId} ${e.kind}`,{rank:Oe(e),row:fr(e,n,We(e.kind))}])).values()].sort((e,n)=>e.rank-n.rank||hr(e.row,n.row)).map(({row:e})=>e)}function vr(t,r){let e=new Map;for(let n of t){let s=n.depth??1,o=e.get(n.toId);n.toId!==r&&(!o||s<(o.depth??1))&&e.set(n.toId,n)}return[...e.values()].map(n=>({edge:n,depth:n.depth??1})).map(({edge:n,depth:s})=>({depth:s,row:fr(n,"to",`${s} ${s===1?"hop":"hops"}`)})).sort((n,s)=>n.depth-s.depth||hr(n.row,s.row)).map(({row:n})=>n)}var br=500,yr=3,xr=20,F=class extends y{constructor(){super(...arguments);this.entityId="";this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1;let{transport:n,entityId:s}=this;if(!n||!s)return;let o=async(l,h)=>{try{let x=await h();e===this.request&&(this.loaded={...this.loaded,[l]:x})}catch(x){let u=x instanceof Error?x.message:String(x);e===this.request&&(this.failures={...this.failures,[l]:u})}};o("provenance",async()=>mr(await n.callTool("catalog_get",{id:s})));let i=Promise.all([$t(l=>n.edgesFrom(s,{maxResults:br,cursor:l})),$t(l=>n.whereUsed(s,{maxResults:br,cursor:l}))]),c=async l=>gr(Ge(l,...await i));o("depends-on",()=>c("depends-on")),o("used-by",()=>c("used-by")),o("downstream",async()=>{let l=await n.lineage(s,{maxDepth:yr});return e===this.request&&(this.truncated=l.truncated),vr(l.chain,s)}),o("drivers",async()=>(await n.driverTree(s)).filter(l=>l.formula).map(l=>({id:null,name:l.name,what:l.formula,mono:!0})))}renderRow(e){let n=e.id===null?null:{name:"entity",id:e.id},s=n?a`<a class="name mono" href=${D(n)}
          @click=${o=>I(this,o,n)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"} ${e.unsure?"unsure":""}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line">${s}<span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:d}
    </li>`}renderList(e,n){if(!n.length)return a`<p class="muted">None</p>`;let s=this.expanded.has(e)||n.length<=xr;return a`<ul>${(s?n:n.slice(0,xr)).map(o=>this.renderRow(o))}</ul>
      ${s?d:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${n.length}</button>`}`}renderSection(e,n,s,o){let i=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${n}></erpl-section-label>
      ${i!==void 0?a`<p class="error" role="alert">Could not load: ${i}</p>`:s===void 0?a`<p class="muted">Loading…</p>`:o(s)}
    </section>`}renderRows(e,n){return this.renderSection(e,n,this.loaded[e],s=>this.renderList(e,s))}render(){if(!this.entityId||!this.transport)return d;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,n=>a`<erpl-kv-table .entries=${n}></erpl-kv-table>`)}
      ${this.renderRows("depends-on","Depends on")} ${this.renderRows("used-by","Used by")}
      ${this.renderSection("downstream","Downstream",this.loaded.downstream,n=>a`${this.renderList("downstream",n)}
          ${this.truncated?a`<p class="meta">The data flow continues beyond ${yr} hops.</p>`:d}`)}
      ${e?this.renderRows("drivers","Drivers"):d}`}};F.styles=[C,w`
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
    `],p([g({attribute:"entity-id"})],F.prototype,"entityId",2),p([A({context:_,subscribe:!0}),g({attribute:!1})],F.prototype,"transport",2),p([v()],F.prototype,"loaded",2),p([v()],F.prototype,"failures",2),p([v()],F.prototype,"expanded",2),p([v()],F.prototype,"truncated",2),F=p([$("erpl-entity-rail")],F);var En=100,Nn=50,Pn=150,E=class extends y{constructor(){super(...arguments);this.selectedId="";this.domain="";this.query="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.error="";this.searches=0}willUpdate(e){e.has("transport")&&(this.types=void 0,this.listings=new Map,this.loadTree()),e.has("query")&&this.query&&(this.text=this.query.trim()),(e.has("transport")||e.has("domain")||e.has("query"))&&this.text&&this.runSearch()}disconnectedCallback(){super.disconnectedCallback(),clearTimeout(this.timer),this.timer=void 0}async attempt(e){this.error="";try{await e()}catch(n){this.error=n instanceof Error?n.message:String(n)}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[n,s]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=n,this.subtypes=s)})}loadRows(e,n){let s=this.transport;if(s)return this.attempt(async()=>{let o=this.listings.get(e),i=await s.search("",{...n,maxResults:En,cursor:o?.nextCursor??void 0});s!==this.transport||this.listings.get(e)!==o||(this.listings=new Map(this.listings).set(e,{entities:[...o?.entities??[],...i.hits.map(c=>c.entity)],nextCursor:i.hasMore?i.nextCursor:null}))})}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let n=++this.searches,s=this.transport,o=this.text,i=e?this.hits:null;if(!o||!s){this.hits=null,this.error="";return}await this.attempt(async()=>{let c=await s.search(o,{domain:this.domain||void 0,maxResults:Nn,cursor:i?.nextCursor??void 0});n===this.searches&&(this.hits={entities:[...i?.entities??[],...c.hits.map(l=>l.entity)],nextCursor:c.hasMore?c.nextCursor:null})})}onInput(){this.text=this.input.value.trim(),clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),Pn)}toggle(e,n){let s=new Set(this.toggled);s.delete(e)||s.add(e),this.toggled=s,n&&s.has(e)&&!this.listings.has(e)&&n()}onKeyDown(e){let n=[...this.renderRoot.querySelectorAll("[data-item]")],s=e.composedPath()[0],o=n.indexOf(s),{key:i}=e;if(i==="ArrowDown")n[Math.min(o+1,n.length-1)]?.focus();else if(i==="ArrowUp"&&o>=0)(n[o-1]??this.input).focus();else if(i==="Enter"&&s===this.input)this.timer!==void 0?this.runSearch():this.hits?.entities[0]&&H(this,{name:"entity",id:this.hits.entities[0].id});else if(i==="ArrowRight"&&s.getAttribute("aria-expanded")==="false"||i==="ArrowLeft"&&s.getAttribute("aria-expanded")==="true")s.click();else return;e.preventDefault()}renderRow(e,n){let s={name:"entity",id:e.id},o=e.displayName&&e.displayName!==e.technicalName;return a`<a
      class="item row level-${n}"
      data-item
      href=${D(s)}
      aria-current=${e.id===this.selectedId?"page":d}
      @click=${i=>I(this,i,s)}
    >
      <span class="mono">${e.technicalName}</span>
      ${o?a`<span class="meta" title=${e.displayName}>${e.displayName}</span>`:d}
    </a>`}renderMore(e,n){return a`<button class="item more level-${e}" data-item @click=${n}>Show more</button>`}renderNode(e,n,s,o,i,c){return a`<button
      class="item node level-${o}"
      data-item
      aria-expanded=${String(i)}
      @click=${()=>this.toggle(e,c)}
    >
      <span class="name">${n}</span><span class="meta">${s}</span>
    </button>`}renderListing(e,n,s,o){let i=this.listings.get(e);if(!i)return d;let c=o?i.entities.filter(o):i.entities;return a`${c.map(l=>this.renderRow(l,s))}
    ${i.nextCursor!==null?this.renderMore(s,()=>this.loadRows(e,n)):d}`}renderType({domain:e,objectType:n,count:s}){let o=`${e}/${n}`,i=this.toggled.has(o),c={domain:e,objectType:n},l=this.subtypes.filter(u=>u.domain===e&&u.objectType===n),h=s>l.reduce((u,b)=>u+b.count,0),x=h?()=>this.loadRows(o,c):void 0;return a`${this.renderNode(o,n,s,1,i,x)}
    ${i?a`${l.map(u=>{let b=`${o}/${u.objectSubtype}`,k={...c,objectSubtype:u.objectSubtype},R=this.toggled.has(b);return a`${this.renderNode(b,u.objectSubtype,u.count,2,R,()=>this.loadRows(b,k))}
          ${R?this.renderListing(b,k,3):d}`})}
        ${h?this.renderListing(o,c,2,u=>!u.objectSubtype):d}`:d}`}renderTree(){if(!this.types)return d;let e=this.types.filter(n=>!this.domain||n.domain===this.domain);return e.length?[...new Set(e.map(n=>n.domain))].map(n=>{let s=e.filter(c=>c.domain===n),o=!this.toggled.has(n),i=s.reduce((c,l)=>c+l.count,0);return a`${this.renderNode(n,n,i,0,o)}
      ${o?s.map(c=>this.renderType(c)):d}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderHits(e){return e.entities.length?a`${e.entities.map(n=>this.renderRow(n,0))}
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
            <a href=${D({name:"discover"})} @click=${e=>I(this,e,{name:"discover"})}>All domains</a>
          </div>`:d}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};E.styles=[C,w`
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
    `],p([g({attribute:"selected-id"})],E.prototype,"selectedId",2),p([g()],E.prototype,"domain",2),p([g()],E.prototype,"query",2),p([A({context:_,subscribe:!0}),g({attribute:!1})],E.prototype,"transport",2),p([v()],E.prototype,"types",2),p([v()],E.prototype,"subtypes",2),p([v()],E.prototype,"toggled",2),p([v()],E.prototype,"listings",2),p([v()],E.prototype,"text",2),p([v()],E.prototype,"hits",2),p([v()],E.prototype,"error",2),p([Jt("input")],E.prototype,"input",2),E=p([$("erpl-catalog-explorer")],E);var oe=class extends y{constructor(){super(...arguments);this.selectedId="";this.domain=""}render(){return a`<erpl-catalog-explorer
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
      </div>`}};oe.styles=[C,w`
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
    `],p([g({attribute:"selected-id"})],oe.prototype,"selectedId",2),p([g()],oe.prototype,"domain",2),p([A({context:_,subscribe:!0}),g({attribute:!1})],oe.prototype,"transport",2),oe=p([$("erpl-discover")],oe);var $r=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],Ye=(t,r)=>t<r?-1:t>r?1:0;function Cr(t){let r=new Map;for(let e of t){let n=m(e.package_or_infoarea);if(!n)continue;let s=m(e.domain)??"",o=s==="BW",i=m(e.system_sid)??"",c=`${o?"infoarea":"package"} ${i} ${n}`,l=r.get(c)??{key:c,name:n,infoarea:o,sid:i,domains:[],count:0};l.domains.includes(s)||(l.domains=[...l.domains,s].sort(Ye)),l.count+=1,r.set(c,l)}return[...r.values()].sort((e,n)=>Ye(e.domains[0],n.domains[0])||Ye(e.name,n.name)||Ye(e.sid,n.sid))}function kr(t){let r=t.next_cursor;return{hits:S(t.hits),next:t.has_more===!0&&typeof r=="number"?r:null}}var wr=t=>/^[\w./<>-]+$/.test(t)?t:`'${t.replaceAll("'","'\\''")}'`;function _r(t,r,e){let n=t.infoarea?"--infoarea":"--package";return`erpl-adt catalog build --sid ${wr(r||"<SID>")} ${n} ${wr(t.name)} --format ${e}`}var jn=500,q=class extends y{constructor(){super(...arguments);this.error="";this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let n=[],s;do{let o=kr(await e.callTool("catalog_search",{query:"",max_results:jn,cursor:s}));n.push(...o.hits),s=o.next??void 0}while(s!==void 0&&e===this.transport);e===this.transport&&(this.scopes=Cr(n))}catch(n){e===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,n){let s=new Set(e.map(o=>o.sid)).size>1;return a`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${e.map(o=>a`<label class="scope">
            <input
              type="radio"
              name="scope"
              .value=${o.key}
              .checked=${o.key===n.key}
              @change=${()=>{this.selected=o.key,this.copied="no"}}
            />
            <span class="name mono">${o.name}</span>
            <span class="meta">${o.infoarea?"InfoArea":"Package"}</span>
            <span class="meta">${o.domains.join(", ")}</span>
            <span class="meta">${o.count} ${o.count===1?"object":"objects"}</span>
            ${s?a`<span class="meta mono">${o.sid}</span>`:d}
          </label>`)}
      </div>
    </section>`}renderFormats(){return a`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${$r.map(e=>a`<label class="tile">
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
    </section>`}renderCommand(e){let n=e.sid||this.typedSid,s=_r(e,n,this.format),o=this.format==="openmetadata"&&!e.domains.some(i=>i==="DDIC"||i==="CDS");return a`<section>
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
              @input=${i=>{let c=i.target;this.typedSid=c.value.trim().toUpperCase(),this.copied="no"}}
            />
          </div>`}
      <div class="command">
        <code class="mono">${s}</code>
        <button type="button" ?disabled=${!n} @click=${()=>this.copy(s)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:d}
      ${o?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:d}
      <p class="note meta">
        Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let e=this.scopes,n=e?.find(s=>s.key===this.selected)??e?.[0];return a`
      <erpl-page-header title="Export" subtitle="Build a fresh feed from SAP with the command line"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${e&&n?[this.renderScopes(e,n),this.renderFormats(),this.renderCommand(n)]:d}
      ${e&&!n?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:d}
      ${this.transport&&!e&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};q.styles=[C,Z,w`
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
    `],p([A({context:_,subscribe:!0}),g({attribute:!1})],q.prototype,"transport",2),p([v()],q.prototype,"scopes",2),p([v()],q.prototype,"error",2),p([v()],q.prototype,"selected",2),p([v()],q.prototype,"format",2),p([v()],q.prototype,"typedSid",2),p([v()],q.prototype,"copied",2),q=p([$("erpl-feed-export")],q);var $e=(t,r,e=!1)=>r?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${t}</span>`:a`<span class=${e?"mono":""}>${t}</span>`;function Tr(t,r){return r==="from"?{id:t.fromId,name:t.fromTechnicalName,type:t.fromObjectType,label:t.fromDisplayName}:{id:t.toId,name:t.toTechnicalName,type:t.toObjectType,label:t.toDisplayName}}var Rr=(t,r)=>t.resolution!==""&&t.resolution!=="resolved"||Tr(t,r).name===null;function Ar(t,r,e,n,s){let o=Tr(t,r);return{id:t.id,cells:[$e(o.name??o.id,e,o.name!==null),$e(o.type??"",e),$e(o.name===null?"Not in the catalog":o.label??"",e),$e(n,e)],...o.name===null?{}:{onClick:()=>s(o.id)}}}function Sr(t,r){return{header:["Name","Type","Description","Relationship"],columns:[3,1,4,2],rows:[...t].sort((e,n)=>Oe(e.edge)-Oe(n.edge)).map(({edge:e,side:n})=>{let s=Rr(e,n),o=e.resolution!==""&&e.resolution!=="resolved"?` · ${e.resolution}`:"";return Ar(e,n,s,`${We(e.kind)}${o}`,r)})}}function Or(t,r){let e=new Map,n=new Set;for(let s of t){let o=e.get(s.toId);(!o||(s.depth??0)<(o.depth??0))&&e.set(s.toId,s),Rr(s,"to")||n.add(s.toId)}return{header:["Name","Type","Description","Hops"],columns:[3,1,4,2],rows:[...e.values()].sort((s,o)=>(s.depth??0)-(o.depth??0)).map(s=>({...Ar(s,"to",!n.has(s.toId),String(s.depth??""),r),id:s.toId}))}}function Er(t){return{header:["Field","Formula"],columns:[1,3],rows:t.map(r=>({id:r.name,cells:[$e(r.name,!1,!0),$e(r.formula,!1,!0)]}))}}var Ct={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},drivers:{label:"Drivers",empty:"No calculated fields"}},kt=t=>t.out!==null||t.in!==null,Nr=t=>t instanceof Error?t.message:String(t),L=class extends y{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.failure="";this.moreFailure="";this.loadingMore=!1;this.headerRequest=0;this.request=0}get current(){return te.includes(this.lens)?this.lens:"used-by"}willUpdate(e){let n=e.has("entityId")||e.has("transport");n&&this.loadEntity(),(n||e.has("lens"))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let n=await this.transport.getEntity(this.entityId);e===this.headerRequest&&(this.entity=n)}catch{}}async fetch(e,n){let s=this.entityId;switch(n){case"used-by":case"depends-on":return{lens:n,...await this.page(e,n)};case"downstream":return{lens:n,lineage:await e.lineage(s)};case"drivers":return{lens:n,fields:await e.driverTree(s)}}}async page(e,n,s){let o=this.entityId,i={edges:[],hasMore:!1,nextCursor:null},c=(x,u)=>u===null?Promise.resolve(i):x(u),l=s,h=[];do{let[x,u]=await Promise.all([c(b=>e.edgesFrom(o,b===void 0?{}:{cursor:b}),l?.out),c(b=>e.whereUsed(o,b===void 0?{}:{cursor:b}),l?.in)]);l={out:x.nextCursor,in:u.nextCursor},h=Ge(n,x.edges,u.edges)}while(!h.length&&kt(l));return{neighbors:h,next:l}}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,!(!this.transport||!this.entityId))try{let n=await this.fetch(this.transport,this.current);e===this.request&&(this.data=n)}catch(n){e===this.request&&(this.failure=Nr(n))}}async loadMore(){let e=this.data;if(!this.transport||!e||!("neighbors"in e)||!kt(e.next)||this.loadingMore)return;let n=this.request;this.loadingMore=!0,this.moreFailure="";try{let s=await this.page(this.transport,e.lens,e.next);if(n!==this.request)return;this.data={lens:e.lens,neighbors:[...e.neighbors,...s.neighbors],next:s.next}}catch(s){n===this.request&&(this.moreFailure=Nr(s))}n===this.request&&(this.loadingMore=!1)}show(e){this.lens=e,H(this,{name:"relate",id:this.entityId,lens:e})}async onTabKey(e){let n=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!n)return;e.preventDefault();let s=te[(te.indexOf(this.current)+n+te.length)%te.length];this.show(s),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return d;let n={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${D(n)} @click=${s=>I(this,s,n)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){let n=s=>H(this,{name:"entity",id:s});switch(e.lens){case"used-by":case"depends-on":return Sr(e.neighbors,n);case"downstream":return Or(e.lineage.chain,n);case"drivers":return Er(e.fields)}}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:d;let n=this.table(e);return a`
      ${ze(e.lens,a`<erpl-divided-table .header=${n.header} .columns=${n.columns} .rows=${n.rows}
          empty-text=${Ct[e.lens].empty}></erpl-divided-table>`)}
      ${e.lens==="downstream"&&e.lineage.truncated?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:d}
      ${"neighbors"in e&&kt(e.next)?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:d}
          </div>`:d}
    `}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar" role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
        ${te.map(n=>a`<button role="tab" aria-selected=${String(n===e)}
            tabindex=${n===e?"0":"-1"} @click=${()=>this.show(n)}>${Ct[n].label}</button>`)}
      </div>
      <div role="tabpanel" aria-label=${Ct[e].label}>${this.renderLens()}</div>
    `}};L.styles=[C,w`
      .subtitle { margin-top: var(--space-xxs); color: var(--ink-muted); overflow-wrap: anywhere; }
      .toolbar { display: flex; flex-wrap: wrap; gap: var(--space-xs); margin: var(--space-md) 0;
        padding: var(--space-xs) 0; border-block: 1px solid var(--line); }
      button { height: 28px; padding: 0 var(--space-sm); border: 1px solid var(--line-strong);
        border-radius: var(--radius-sm); background: var(--canvas-bg); color: var(--ink); font: inherit;
        cursor: pointer; }
      button:hover:not(:disabled) { background: var(--inset-bg); }
      button[aria-selected='true'] { border-color: var(--primary); color: var(--primary); font-weight: 600; }
      .after { margin-top: var(--space-sm); display: flex; flex-wrap: wrap; align-items: center;
        gap: var(--space-sm); }
      .note { color: var(--ink-muted); }
      .error { color: var(--danger); }
    `],p([g({attribute:"entity-id"})],L.prototype,"entityId",2),p([g()],L.prototype,"lens",2),p([A({context:_,subscribe:!0}),g({attribute:!1})],L.prototype,"transport",2),p([v()],L.prototype,"entity",2),p([v()],L.prototype,"data",2),p([v()],L.prototype,"failure",2),p([v()],L.prototype,"moreFailure",2),p([v()],L.prototype,"loadingMore",2),L=p([$("erpl-relationships")],L);var Dr=t=>t.slice(0,16);function Dn(t){let[r,e,n]=t.slice(0,10).split("-").map(Number);return!r||!e||!n?Dr(t):`${Ve(new Date(r,e-1,n),new Date)} ${t.slice(11,16)}`}function Pr(t,r){if(t==="ok"||t==="")return d;let e=t.charAt(0).toUpperCase()+t.slice(1);return a`<erpl-pill slot=${r??d} kind="warning">${e}</erpl-pill>`}var jr=t=>t.finishedAt||t.startedAt,ie=class extends y{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[n,s]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:n,runs:s})}catch(n){e===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}renderStrip(e){let n=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${n.map(([s,o,i])=>a`<div class="stat">
          <div class="caps">${s.toUpperCase()}</div>
          <div class="value ${i?"warn":""}">${o}</div>
        </div>`)}
    </div>`}renderRuns(e){let n=e.map(s=>({id:s.id,cells:[a`<span class="mono">${Dr(jr(s))}</span>`,s.scope,a`<span class="muted">${s.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${sr(s)}</span>${Pr(s.status)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[2,3,2,4]}
        .rows=${n}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${Dn(jr(e))} · ${e.scope}`:""}>
        ${e?Pr(e.status,"pill"):d}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:d}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};ie.styles=[C,Z,w`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([A({context:_,subscribe:!0}),g({attribute:!1})],ie.prototype,"transport",2),p([v()],ie.prototype,"data",2),p([v()],ie.prototype,"error",2),ie=p([$("erpl-sync-status")],ie);var X=class extends y{constructor(){super();this.route={name:"discover"};this.addEventListener(ht,e=>{e.stopPropagation(),this.router?.navigate(e.detail.route)})}connectedCallback(){super.connectedCallback(),this.router=new Fe,this.route=this.router.route,this.router.subscribe(e=>this.route=e)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <main class=${e?"flush":""}>${this.view(this.route)}</main>`}view(e){switch(e.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${e.name==="entity"?e.id:""}
          domain=${e.name==="discover"&&e.domain||d}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${e.id} lens=${e.lens??"used-by"}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${e.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export></erpl-feed-export>`}}};X.styles=[C,w`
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
    `],p([ut({context:_}),g({attribute:!1})],X.prototype,"transport",2),p([v()],X.prototype,"route",2),X=p([$("erpl-app-shell")],X);function In(t){return{periods:T(t.periods),calculationType:f(t.calculation_type),stockKeyfigure:f(t.stock_keyfigure),demandKeyfigure:f(t.demand_keyfigure),timeGranularity:f(t.time_granularity)}}function Mn(t){let r=M(t.infoobject);if(!r)return null;let e=M(r.stock_coverage),n=f(r.iobj_type),s=f(r.inventory_type);return{iobjType:n,aggregation:f(r.aggregation),exceptionAggregation:f(r.exception_aggregation),exceptionRefIobj:f(r.exception_ref_iobj),unitIobj:f(r.unit_iobj),fixedUnit:f(r.fixed_unit),fixedCurrency:f(r.fixed_currency),decimals:T(r.decimals),inventoryType:s,inflowIobj:f(r.inflow_iobj),outflowIobj:f(r.outflow_iobj),valueChangeIobj:f(r.value_change_iobj),stockCoverage:e&&In(e),hasMasterData:O(r.has_master_data),hasTexts:O(r.has_texts),textsLanguageDependent:O(r.texts_language_dependent),textsTimeDependent:O(r.texts_time_dependent),hasHierarchies:O(r.has_hierarchies),hierarchyTimeDependency:f(M(r.hierarchy_props)?.time_dependency),compounding:Q(S(t.iobj_compounding).map(o=>o.compound_iobj)),attributes:S(t.iobj_attributes).map(o=>({name:f(o.attribute_iobj)??"",type:f(o.attr_type),timeDependent:O(o.time_dependent),navName:f(o.nav_name)})),isKeyFigure:n==="KYF",isNonCumulative:s==="1"||s==="2"}}var Ir={activate_data:["Activate data","activateData"],write_changelog:["Write change log","writeChangelog"],unique_records:["Unique data records","uniqueDataRecords"],direct_update:["Direct update","directUpdate"],planning_mode:["Planning mode","planningMode"],is_ncum:["Non-cumulative key figures","isNcum"],snapshot:["Snapshot scenario","snapShotScenario"],cube_delta_only:["Cube delta only","cubeDeltaOnly"]};function Ln(t){let r=M(t.adso_settings);if(!r)return null;let e=new Set(["ncumtim",...Object.values(Ir).map(([,o])=>o)]),n=[];for(let[o,[i]]of Object.entries(Ir)){let c=O(r[o]);c!==null&&n.push({label:i,value:c?"Yes":"No"})}let s=f(r.ncum_time);s!==null&&n.push({label:"Non-cumulative time characteristic",value:s});for(let[o,i]of Object.entries(M(r.settings)??{})){let c=f(i);!e.has(o)&&c!==null&&n.push({label:o,value:c})}return{modelType:f(r.model_type),rows:n}}function Bn(t){let r={};for(let[e,n]of Object.entries(t)){let s=f(n);s!==null&&(r[e]=s)}return{leftFields:Q(t.left_fields),rightFields:Q(t.right_fields),properties:r}}function Un(t){return["hcpr_settings","hcpr_nodes","hcpr_inputs","hcpr_mappings"].some(e=>e in t)?{nodes:S(t.hcpr_nodes).map(e=>({name:f(e.node)??"",type:f(e.node_type),isDefault:O(e.is_default)??!1,joins:S(e.joins).map(Bn)})),inputs:S(t.hcpr_inputs).map(e=>({node:f(e.node)??"",input:f(e.input)??"",alias:f(e.alias),provider:f(e.provider),providerType:f(e.provider_type)})),mappings:S(t.hcpr_mappings).map(e=>({node:f(e.node)??"",input:f(e.input)??"",target:f(e.target_field)??"",source:f(e.source_field),constant:typeof e.constant=="string"?e.constant:null,isNull:O(e.is_null)??!1}))}:null}function qn(t){if(!["trfn_settings","trfn_rules","trfn_routines"].some(n=>n in t))return null;let e=M(t.trfn_settings);return{sourceName:f(e?.source_name),sourceType:f(e?.source_type),targetName:f(e?.target_name),targetType:f(e?.target_type),rules:S(t.trfn_rules).map(n=>({ruleId:f(n.rule_id),groupId:f(n.group_id),ruleType:f(n.rule_type),kind:f(n.kind),sourceFields:Q(n.source_fields),targetFields:Q(n.target_fields),formula:f(n.formula),constant:f(n.constant),lookupObject:f(n.lookup_object),lookupType:f(n.lookup_type),routineClass:f(n.routine_class),routineMethod:f(n.routine_method)})),routines:S(t.trfn_routines).map(n=>({kind:f(n.kind),className:f(n.class_name),method:f(n.method),field:f(n.field),source:f(n.abap_source)}))}}function Mr(t){if(!N(t))return null;let r=Q(t.unknown_parts);return{raw:t,infoObject:Mn(t),adso:Ln(t),hcpr:Un(t),trfn:qn(t),schemaComplete:O(t.schema_complete)??!0,unknownParts:r,unknownPartsTotal:T(t.unknown_parts_total)??r.length}}function Fn(t){let r=M(t?.exception_aggregation),e=f(r?.type);if(!r||e===null)return null;let n=Q(r.ref_characteristics),s=n.length?n.join(", "):f(r.ref_characteristic);return s===null?e:`${e} by ${s}`}function Hn(t){let r=M(t.annotations);return{name:m(t.name)??"",dataType:m(t.data_type),role:m(t.role),description:m(t.description),length:T(t.length),decimals:T(t.decimals),aggregation:m(t.aggregation),unit:m(t.unit),formula:m(t.formula),isKey:O(t.is_key)??!1,checkTable:m(t.check_table),fixedValues:Array.isArray(t.fixed_values)?t.fixed_values:null,sourceExpression:m(t.source_expression),annotations:Array.isArray(t.annotations)?t.annotations:null,notes:r,exceptionAggregation:Fn(r),nonCumulative:r?.non_cumulative===!0}}function Qe(t){let r=m(t.biz_curated_by),e=m(t.biz_curated_at);return{id:m(t.id)??"",domain:m(t.domain)??"",objectType:m(t.object_type)??"",objectSubtype:m(t.object_subtype),technicalName:m(t.technical_name)??"",displayName:m(t.display_name)??"",packageOrInfoarea:m(t.package_or_infoarea),bizDefinition:m(t.biz_definition),bizOwner:m(t.biz_owner),bizLob:m(t.biz_lob),bizConfidentiality:m(t.biz_confidentiality),bizCuratedBy:r,bizCuratedAt:e,extractedAt:m(t.extracted_at),changedAt:m(t.changed_at),sourceTable:m(t.source_table),fields:S(t.fields).map(Hn),bw:Mr(t.bw),isCurated:r!==null||e!==null}}function Lr(t){return{hits:S(t.hits).map(r=>({entity:Qe(r),score:typeof r.score=="number"?r.score:0})),hasMore:O(t.has_more)??!1,nextCursor:T(t.next_cursor)}}function Br(t){return{id:m(t.id)??"",fromId:m(t.from_id)??"",toId:m(t.to_id)??"",kind:m(t.kind)??"",resolution:m(t.resolution)??"",detail:M(t.detail),depth:T(t.depth),fromTechnicalName:m(t.from_technical_name),fromObjectType:m(t.from_object_type),fromDisplayName:m(t.from_display_name),toTechnicalName:m(t.to_technical_name),toObjectType:m(t.to_object_type),toDisplayName:m(t.to_display_name)}}function _t(t){return{edges:S(t.edges).map(Br),hasMore:O(t.has_more)??!1,nextCursor:T(t.next_cursor)}}function Ur(t){return{chain:S(t.chain).map(Br),truncated:O(t.truncated)??!1,truncatedBy:m(t.truncated_by)}}function qr(t){return S(t.fields).map(r=>({name:m(r.name)??"",formula:m(r.formula)??""}))}function zn(t){return{id:m(t.id)??"",startedAt:m(t.started_at)??"",finishedAt:m(t.finished_at)??"",mode:m(t.mode)??"",scope:m(t.scope)??"",added:T(t.added)??0,changed:T(t.changed)??0,removed:T(t.removed)??0,unchanged:T(t.unchanged)??0,status:m(t.status)??""}}function Fr(t){return S(t.runs).map(zn)}function Hr(t){let r=M(t.cache_last_run);return{entityCount:T(t.entity_count)??0,fieldCount:T(t.field_count)??0,edgeCount:T(t.edge_count)??0,unresolvedEdgeCount:T(t.unresolved_edge_count)??0,curatedEntityCount:T(t.curated_entity_count)??0,schemaVersion:T(t.schema_version)??0,cacheSyncedAt:m(t.cache_synced_at),cacheLastRun:r&&{finishedAt:m(r.finished_at)??"",scope:m(r.scope)??"",status:m(r.status)??""}}}function zr(t){return{domain:m(t.domain)??"",objectType:m(t.object_type)??"",count:T(t.count)??0}}function Jr(t){return S(t.types).map(zr)}function Kr(t){return S(t.subtypes).map(r=>({...zr(r),objectSubtype:m(r.object_subtype)??""}))}var P=class extends Error{constructor(e,n,s){super(n);this.kind=e;this.name="CatalogError";this.code=s}};function Vr(t){let{code:r,message:e}=t??{};return new P("rpc",typeof e=="string"?e:"Unknown MCP error",typeof r=="number"?r:void 0)}function Wr(t){if(t instanceof P)return t;let r=t instanceof Error?t.message:String(t);return new P("transport",r)}var Jn=t=>Object.fromEntries(Object.entries(t).filter(([,r])=>r!==void 0));function Kn(t){let r=Array.isArray(t.content)?t.content[0]:void 0,e=N(r)&&typeof r.text=="string"?r.text:"The tool failed";try{let n=JSON.parse(e),s=N(n)&&N(n.error)?n.error:n;if(N(s)&&typeof s.message=="string")return new P("tool",s.message)}catch{}return new P("tool",e)}function Vn(t){if(!N(t))throw new P("protocol","Empty response from the MCP server");if(t.isError===!0)throw Kn(t);if(N(t.structuredContent))return t.structuredContent;let r=Array.isArray(t.content)?t.content[0]:void 0;if(N(r)&&typeof r.text=="string"){try{let e=JSON.parse(r.text);if(N(e))return e}catch{}throw new P("protocol","The tool returned no JSON object")}throw new P("protocol","The tool returned no content")}var Xe=class{async callTool(r,e={}){return Vn(await this.toolsCall(r,Jn(e)))}async search(r,e={}){return Lr(await this.callTool("catalog_search",{query:r,mode:e.mode,max_results:e.maxResults,cursor:e.cursor,domain:e.domain,object_type:e.objectType,subtype:e.objectSubtype,curated_only:e.curatedOnly}))}async getEntity(r){try{return Qe(await this.callTool("catalog_get",{id:r}))}catch(e){if(e instanceof P&&e.message.startsWith("No entity with id"))return null;throw e}}async whereUsed(r,e={}){let n={id:r,max_results:e.maxResults,cursor:e.cursor};return _t(await this.callTool("catalog_where_used",n))}async edgesFrom(r,e={}){return _t(await this.callTool("catalog_edges",{id:r,kinds:e.kinds?.length?e.kinds:void 0,max_results:e.maxResults,cursor:e.cursor}))}async lineage(r,e={}){let n={id:r,max_depth:e.maxDepth};return Ur(await this.callTool("catalog_lineage",n))}async driverTree(r){return qr(await this.callTool("catalog_driver_tree",{id:r}))}async syncStatus(r={}){let e={max_results:r.maxResults};return Fr(await this.callTool("catalog_sync_status",e))}async stats(){return Hr(await this.callTool("catalog_stats"))}async objectTypes(r){let e={query:r||void 0};return Jr(await this.callTool("catalog_object_types",e))}async objectSubtypes(r){let e={query:r||void 0};return Kr(await this.callTool("catalog_object_subtypes",e))}async annotate(r,e){let{definition:n,owner:s,lob:o,confidentiality:i}=e;await this.callTool("catalog_annotate",{id:r,definition:n,owner:s,lob:o,confidentiality:i})}};var Ze=class extends Xe{constructor(e={}){super();this.nextId=1;this.url=`${(e.baseUrl??"").replace(/\/+$/,"")}/mcp`,this.fetch=e.fetch??((n,s)=>fetch(n,s)),this.timeoutMs=e.timeoutMs??3e4}async toolsCall(e,n){let s,o;try{s=await this.fetch(this.url,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify({jsonrpc:"2.0",id:this.nextId++,method:"tools/call",params:{name:e,arguments:n}}),signal:AbortSignal.timeout(this.timeoutMs)}),o=await s.text()}catch(c){throw Wr(c)}let i;try{i=JSON.parse(o)}catch{}if(i?.error)throw Vr(i.error);if(!s.ok)throw new P("transport",`The catalog server answered HTTP ${s.status}`);if(!i)throw new P("protocol","The catalog server did not answer with JSON");return i.result}};var Gr=document.querySelector("erpl-app-shell");Gr instanceof X&&(Gr.transport=new Ze);
