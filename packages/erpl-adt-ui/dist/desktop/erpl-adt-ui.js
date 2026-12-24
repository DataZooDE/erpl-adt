var Er=Object.defineProperty;var Nr=Object.getOwnPropertyDescriptor;var p=(s,r,e,t)=>{for(var i=t>1?void 0:t?Nr(r,e):r,n=s.length-1,o;n>=0;n--)(o=s[n])&&(i=(t?o(r,e,i):o(i))||i);return t&&i&&Er(r,e,i),i};var Ae=globalThis,_e=Ae.ShadowRoot&&(Ae.ShadyCSS===void 0||Ae.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,We=Symbol(),gt=new WeakMap,be=class{constructor(r,e,t){if(this._$cssResult$=!0,t!==We)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=r,this.t=e}get styleSheet(){let r=this.o,e=this.t;if(_e&&r===void 0){let t=e!==void 0&&e.length===1;t&&(r=gt.get(e)),r===void 0&&((this.o=r=new CSSStyleSheet).replaceSync(this.cssText),t&&gt.set(e,r))}return r}toString(){return this.cssText}},bt=s=>new be(typeof s=="string"?s:s+"",void 0,We),y=(s,...r)=>{let e=s.length===1?s[0]:r.reduce((t,i,n)=>t+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(i)+s[n+1],s[0]);return new be(e,s,We)},yt=(s,r)=>{if(_e)s.adoptedStyleSheets=r.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of r){let t=document.createElement("style"),i=Ae.litNonce;i!==void 0&&t.setAttribute("nonce",i),t.textContent=e.cssText,s.appendChild(t)}},Je=_e?s=>s:s=>s instanceof CSSStyleSheet?(r=>{let e="";for(let t of r.cssRules)e+=t.cssText;return bt(e)})(s):s;var{is:Dr,defineProperty:Or,getOwnPropertyDescriptor:Mr,getOwnPropertyNames:Ir,getOwnPropertySymbols:Lr,getPrototypeOf:jr}=Object,Se=globalThis,xt=Se.trustedTypes,Ur=xt?xt.emptyScript:"",Br=Se.reactiveElementPolyfillSupport,ye=(s,r)=>s,xe={toAttribute(s,r){switch(r){case Boolean:s=s?Ur:null;break;case Object:case Array:s=s==null?s:JSON.stringify(s)}return s},fromAttribute(s,r){let e=s;switch(r){case Boolean:e=s!==null;break;case Number:e=s===null?null:Number(s);break;case Object:case Array:try{e=JSON.parse(s)}catch{e=null}}return e}},Te=(s,r)=>!Dr(s,r),$t={attribute:!0,type:String,converter:xe,reflect:!1,useDefault:!1,hasChanged:Te};Symbol.metadata??=Symbol("metadata"),Se.litPropertyMetadata??=new WeakMap;var B=class extends HTMLElement{static addInitializer(r){this._$Ei(),(this.l??=[]).push(r)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(r,e=$t){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(r)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(r,e),!e.noAccessor){let t=Symbol(),i=this.getPropertyDescriptor(r,t,e);i!==void 0&&Or(this.prototype,r,i)}}static getPropertyDescriptor(r,e,t){let{get:i,set:n}=Mr(this.prototype,r)??{get(){return this[e]},set(o){this[e]=o}};return{get:i,set(o){let c=i?.call(this);n?.call(this,o),this.requestUpdate(r,c,t)},configurable:!0,enumerable:!0}}static getPropertyOptions(r){return this.elementProperties.get(r)??$t}static _$Ei(){if(this.hasOwnProperty(ye("elementProperties")))return;let r=jr(this);r.finalize(),r.l!==void 0&&(this.l=[...r.l]),this.elementProperties=new Map(r.elementProperties)}static finalize(){if(this.hasOwnProperty(ye("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(ye("properties"))){let e=this.properties,t=[...Ir(e),...Lr(e)];for(let i of t)this.createProperty(i,e[i])}let r=this[Symbol.metadata];if(r!==null){let e=litPropertyMetadata.get(r);if(e!==void 0)for(let[t,i]of e)this.elementProperties.set(t,i)}this._$Eh=new Map;for(let[e,t]of this.elementProperties){let i=this._$Eu(e,t);i!==void 0&&this._$Eh.set(i,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(r){let e=[];if(Array.isArray(r)){let t=new Set(r.flat(1/0).reverse());for(let i of t)e.unshift(Je(i))}else r!==void 0&&e.push(Je(r));return e}static _$Eu(r,e){let t=e.attribute;return t===!1?void 0:typeof t=="string"?t:typeof r=="string"?r.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(r=>this.enableUpdating=r),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(r=>r(this))}addController(r){(this._$EO??=new Set).add(r),this.renderRoot!==void 0&&this.isConnected&&r.hostConnected?.()}removeController(r){this._$EO?.delete(r)}_$E_(){let r=new Map,e=this.constructor.elementProperties;for(let t of e.keys())this.hasOwnProperty(t)&&(r.set(t,this[t]),delete this[t]);r.size>0&&(this._$Ep=r)}createRenderRoot(){let r=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return yt(r,this.constructor.elementStyles),r}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(r=>r.hostConnected?.())}enableUpdating(r){}disconnectedCallback(){this._$EO?.forEach(r=>r.hostDisconnected?.())}attributeChangedCallback(r,e,t){this._$AK(r,t)}_$ET(r,e){let t=this.constructor.elementProperties.get(r),i=this.constructor._$Eu(r,t);if(i!==void 0&&t.reflect===!0){let n=(t.converter?.toAttribute!==void 0?t.converter:xe).toAttribute(e,t.type);this._$Em=r,n==null?this.removeAttribute(i):this.setAttribute(i,n),this._$Em=null}}_$AK(r,e){let t=this.constructor,i=t._$Eh.get(r);if(i!==void 0&&this._$Em!==i){let n=t.getPropertyOptions(i),o=typeof n.converter=="function"?{fromAttribute:n.converter}:n.converter?.fromAttribute!==void 0?n.converter:xe;this._$Em=i;let c=o.fromAttribute(e,n.type);this[i]=c??this._$Ej?.get(i)??c,this._$Em=null}}requestUpdate(r,e,t,i=!1,n){if(r!==void 0){let o=this.constructor;if(i===!1&&(n=this[r]),t??=o.getPropertyOptions(r),!((t.hasChanged??Te)(n,e)||t.useDefault&&t.reflect&&n===this._$Ej?.get(r)&&!this.hasAttribute(o._$Eu(r,t))))return;this.C(r,e,t)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(r,e,{useDefault:t,reflect:i,wrapped:n},o){t&&!(this._$Ej??=new Map).has(r)&&(this._$Ej.set(r,o??e??this[r]),n!==!0||o!==void 0)||(this._$AL.has(r)||(this.hasUpdated||t||(e=void 0),this._$AL.set(r,e)),i===!0&&this._$Em!==r&&(this._$Eq??=new Set).add(r))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let r=this.scheduleUpdate();return r!=null&&await r,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[i,n]of this._$Ep)this[i]=n;this._$Ep=void 0}let t=this.constructor.elementProperties;if(t.size>0)for(let[i,n]of t){let{wrapped:o}=n,c=this[i];o!==!0||this._$AL.has(i)||c===void 0||this.C(i,void 0,n,c)}}let r=!1,e=this._$AL;try{r=this.shouldUpdate(e),r?(this.willUpdate(e),this._$EO?.forEach(t=>t.hostUpdate?.()),this.update(e)):this._$EM()}catch(t){throw r=!1,this._$EM(),t}r&&this._$AE(e)}willUpdate(r){}_$AE(r){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(r)),this.updated(r)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(r){return!0}update(r){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(r){}firstUpdated(r){}};B.elementStyles=[],B.shadowRootOptions={mode:"open"},B[ye("elementProperties")]=new Map,B[ye("finalized")]=new Map,Br?.({ReactiveElement:B}),(Se.reactiveElementVersions??=[]).push("2.1.2");var Ge=globalThis,wt=s=>s,Pe=Ge.trustedTypes,kt=Pe?Pe.createPolicy("lit-html",{createHTML:s=>s}):void 0,Qe="$lit$",q=`lit$${Math.random().toFixed(9).slice(2)}$`,Xe="?"+q,qr=`<${Xe}>`,ee=document,we=()=>ee.createComment(""),ke=s=>s===null||typeof s!="object"&&typeof s!="function",Ze=Array.isArray,Tt=s=>Ze(s)||typeof s?.[Symbol.iterator]=="function",Ye=`[ 	
\f\r]`,$e=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,Ct=/-->/g,Rt=/>/g,X=RegExp(`>|${Ye}(?:([^\\s"'>=/]+)(${Ye}*=${Ye}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),At=/'/g,_t=/"/g,Pt=/^(?:script|style|textarea|title)$/i,et=s=>(r,...e)=>({_$litType$:s,strings:r,values:e}),a=et(1),tt=et(2),Rs=et(3),_=Symbol.for("lit-noChange"),d=Symbol.for("lit-nothing"),St=new WeakMap,Z=ee.createTreeWalker(ee,129);function Et(s,r){if(!Ze(s)||!s.hasOwnProperty("raw"))throw Error("invalid template strings array");return kt!==void 0?kt.createHTML(r):r}var Nt=(s,r)=>{let e=s.length-1,t=[],i,n=r===2?"<svg>":r===3?"<math>":"",o=$e;for(let c=0;c<e;c++){let l=s[c],u,b,m=-1,v=0;for(;v<l.length&&(o.lastIndex=v,b=o.exec(l),b!==null);)v=o.lastIndex,o===$e?b[1]==="!--"?o=Ct:b[1]!==void 0?o=Rt:b[2]!==void 0?(Pt.test(b[2])&&(i=RegExp("</"+b[2],"g")),o=X):b[3]!==void 0&&(o=X):o===X?b[0]===">"?(o=i??$e,m=-1):b[1]===void 0?m=-2:(m=o.lastIndex-b[2].length,u=b[1],o=b[3]===void 0?X:b[3]==='"'?_t:At):o===_t||o===At?o=X:o===Ct||o===Rt?o=$e:(o=X,i=void 0);let w=o===X&&s[c+1].startsWith("/>")?" ":"";n+=o===$e?l+qr:m>=0?(t.push(u),l.slice(0,m)+Qe+l.slice(m)+q+w):l+q+(m===-2?c:w)}return[Et(s,n+(s[e]||"<?>")+(r===2?"</svg>":r===3?"</math>":"")),t]},Ce=class s{constructor({strings:r,_$litType$:e},t){let i;this.parts=[];let n=0,o=0,c=r.length-1,l=this.parts,[u,b]=Nt(r,e);if(this.el=s.createElement(u,t),Z.currentNode=this.el.content,e===2||e===3){let m=this.el.content.firstChild;m.replaceWith(...m.childNodes)}for(;(i=Z.nextNode())!==null&&l.length<c;){if(i.nodeType===1){if(i.hasAttributes())for(let m of i.getAttributeNames())if(m.endsWith(Qe)){let v=b[o++],w=i.getAttribute(m).split(q),C=/([.?@])?(.*)/.exec(v);l.push({type:1,index:n,name:C[2],strings:w,ctor:C[1]==="."?Ne:C[1]==="?"?De:C[1]==="@"?Oe:re}),i.removeAttribute(m)}else m.startsWith(q)&&(l.push({type:6,index:n}),i.removeAttribute(m));if(Pt.test(i.tagName)){let m=i.textContent.split(q),v=m.length-1;if(v>0){i.textContent=Pe?Pe.emptyScript:"";for(let w=0;w<v;w++)i.append(m[w],we()),Z.nextNode(),l.push({type:2,index:++n});i.append(m[v],we())}}}else if(i.nodeType===8)if(i.data===Xe)l.push({type:2,index:n});else{let m=-1;for(;(m=i.data.indexOf(q,m+1))!==-1;)l.push({type:7,index:n}),m+=q.length-1}n++}}static createElement(r,e){let t=ee.createElement("template");return t.innerHTML=r,t}};function te(s,r,e=s,t){if(r===_)return r;let i=t!==void 0?e._$Co?.[t]:e._$Cl,n=ke(r)?void 0:r._$litDirective$;return i?.constructor!==n&&(i?._$AO?.(!1),n===void 0?i=void 0:(i=new n(s),i._$AT(s,e,t)),t!==void 0?(e._$Co??=[])[t]=i:e._$Cl=i),i!==void 0&&(r=te(s,i._$AS(s,r.values),i,t)),r}var Ee=class{constructor(r,e){this._$AV=[],this._$AN=void 0,this._$AD=r,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(r){let{el:{content:e},parts:t}=this._$AD,i=(r?.creationScope??ee).importNode(e,!0);Z.currentNode=i;let n=Z.nextNode(),o=0,c=0,l=t[0];for(;l!==void 0;){if(o===l.index){let u;l.type===2?u=new le(n,n.nextSibling,this,r):l.type===1?u=new l.ctor(n,l.name,l.strings,this,r):l.type===6&&(u=new Me(n,this,r)),this._$AV.push(u),l=t[++c]}o!==l?.index&&(n=Z.nextNode(),o++)}return Z.currentNode=ee,i}p(r){let e=0;for(let t of this._$AV)t!==void 0&&(t.strings!==void 0?(t._$AI(r,t,e),e+=t.strings.length-2):t._$AI(r[e])),e++}},le=class s{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(r,e,t,i){this.type=2,this._$AH=d,this._$AN=void 0,this._$AA=r,this._$AB=e,this._$AM=t,this.options=i,this._$Cv=i?.isConnected??!0}get parentNode(){let r=this._$AA.parentNode,e=this._$AM;return e!==void 0&&r?.nodeType===11&&(r=e.parentNode),r}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(r,e=this){r=te(this,r,e),ke(r)?r===d||r==null||r===""?(this._$AH!==d&&this._$AR(),this._$AH=d):r!==this._$AH&&r!==_&&this._(r):r._$litType$!==void 0?this.$(r):r.nodeType!==void 0?this.T(r):Tt(r)?this.k(r):this._(r)}O(r){return this._$AA.parentNode.insertBefore(r,this._$AB)}T(r){this._$AH!==r&&(this._$AR(),this._$AH=this.O(r))}_(r){this._$AH!==d&&ke(this._$AH)?this._$AA.nextSibling.data=r:this.T(ee.createTextNode(r)),this._$AH=r}$(r){let{values:e,_$litType$:t}=r,i=typeof t=="number"?this._$AC(r):(t.el===void 0&&(t.el=Ce.createElement(Et(t.h,t.h[0]),this.options)),t);if(this._$AH?._$AD===i)this._$AH.p(e);else{let n=new Ee(i,this),o=n.u(this.options);n.p(e),this.T(o),this._$AH=n}}_$AC(r){let e=St.get(r.strings);return e===void 0&&St.set(r.strings,e=new Ce(r)),e}k(r){Ze(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,t,i=0;for(let n of r)i===e.length?e.push(t=new s(this.O(we()),this.O(we()),this,this.options)):t=e[i],t._$AI(n),i++;i<e.length&&(this._$AR(t&&t._$AB.nextSibling,i),e.length=i)}_$AR(r=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);r!==this._$AB;){let t=wt(r).nextSibling;wt(r).remove(),r=t}}setConnected(r){this._$AM===void 0&&(this._$Cv=r,this._$AP?.(r))}},re=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(r,e,t,i,n){this.type=1,this._$AH=d,this._$AN=void 0,this.element=r,this.name=e,this._$AM=i,this.options=n,t.length>2||t[0]!==""||t[1]!==""?(this._$AH=Array(t.length-1).fill(new String),this.strings=t):this._$AH=d}_$AI(r,e=this,t,i){let n=this.strings,o=!1;if(n===void 0)r=te(this,r,e,0),o=!ke(r)||r!==this._$AH&&r!==_,o&&(this._$AH=r);else{let c=r,l,u;for(r=n[0],l=0;l<n.length-1;l++)u=te(this,c[t+l],e,l),u===_&&(u=this._$AH[l]),o||=!ke(u)||u!==this._$AH[l],u===d?r=d:r!==d&&(r+=(u??"")+n[l+1]),this._$AH[l]=u}o&&!i&&this.j(r)}j(r){r===d?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,r??"")}},Ne=class extends re{constructor(){super(...arguments),this.type=3}j(r){this.element[this.name]=r===d?void 0:r}},De=class extends re{constructor(){super(...arguments),this.type=4}j(r){this.element.toggleAttribute(this.name,!!r&&r!==d)}},Oe=class extends re{constructor(r,e,t,i,n){super(r,e,t,i,n),this.type=5}_$AI(r,e=this){if((r=te(this,r,e,0)??d)===_)return;let t=this._$AH,i=r===d&&t!==d||r.capture!==t.capture||r.once!==t.once||r.passive!==t.passive,n=r!==d&&(t===d||i);i&&this.element.removeEventListener(this.name,this,t),n&&this.element.addEventListener(this.name,this,r),this._$AH=r}handleEvent(r){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,r):this._$AH.handleEvent(r)}},Me=class{constructor(r,e,t){this.element=r,this.type=6,this._$AN=void 0,this._$AM=e,this.options=t}get _$AU(){return this._$AM._$AU}_$AI(r){te(this,r)}},Dt={M:Qe,P:q,A:Xe,C:1,L:Nt,R:Ee,D:Tt,V:te,I:le,H:re,N:De,U:Oe,B:Ne,F:Me},Fr=Ge.litHtmlPolyfillSupport;Fr?.(Ce,le),(Ge.litHtmlVersions??=[]).push("3.3.3");var Ot=(s,r,e)=>{let t=e?.renderBefore??r,i=t._$litPart$;if(i===void 0){let n=e?.renderBefore??null;t._$litPart$=i=new le(r.insertBefore(we(),n),n,void 0,e??{})}return i._$AI(s),i};var rt=globalThis,g=class extends B{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let r=super.createRenderRoot();return this.renderOptions.renderBefore??=r.firstChild,r}update(r){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(r),this._$Do=Ot(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return _}};g._$litElement$=!0,g.finalized=!0,rt.litElementHydrateSupport?.({LitElement:g});var Hr=rt.litElementPolyfillSupport;Hr?.({LitElement:g});(rt.litElementVersions??=[]).push("4.2.2");var x=s=>(r,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(s,r)}):customElements.define(s,r)};var Vr={attribute:!0,type:String,converter:xe,reflect:!1,hasChanged:Te},zr=(s=Vr,r,e)=>{let{kind:t,metadata:i}=e,n=globalThis.litPropertyMetadata.get(i);if(n===void 0&&globalThis.litPropertyMetadata.set(i,n=new Map),t==="setter"&&((s=Object.create(s)).wrapped=!0),n.set(e.name,s),t==="accessor"){let{name:o}=e;return{set(c){let l=r.get.call(this);r.set.call(this,c),this.requestUpdate(o,l,s,!0,c)},init(c){return c!==void 0&&this.C(o,void 0,s,c),c}}}if(t==="setter"){let{name:o}=e;return function(c){let l=this[o];r.call(this,c),this.requestUpdate(o,l,s,!0,c)}}throw Error("Unsupported decorator location: "+t)};function h(s){return(r,e)=>typeof e=="object"?zr(s,r,e):((t,i,n)=>{let o=i.hasOwnProperty(n);return i.constructor.createProperty(n,t),o?Object.getOwnPropertyDescriptor(i,n):void 0})(s,r,e)}function f(s){return h({...s,state:!0,attribute:!1})}var se=(s,r,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof r!="object"&&Object.defineProperty(s,r,e),e);function Mt(s,r){return(e,t,i)=>{let n=o=>o.renderRoot?.querySelector(s)??null;if(r){let{get:o,set:c}=typeof t=="object"?e:i??(()=>{let l=Symbol();return{get(){return this[l]},set(u){this[l]=u}}})();return se(e,t,{get(){let l=o.call(this);return l===void 0&&(l=n(this),(l!==null||this.hasUpdated)&&c.call(this,l)),l}})}return se(e,t,{get(){return n(this)}})}}var $=y`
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
`,V=y`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var ie=class extends g{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};ie.styles=[$,V,y`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],p([h()],ie.prototype,"text",2),p([h({type:Boolean,reflect:!0,attribute:"on-sidebar"})],ie.prototype,"onSidebar",2),ie=p([x("erpl-section-label")],ie);var z=class extends Event{constructor(r,e,t,i){super("context-request",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e,this.callback=t,this.subscribe=i??!1}};var de=class{constructor(r,e,t,i){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(n,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=n,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(n,o)),this.unsubscribe=o},this.host=r,e.context!==void 0){let n=e;this.context=n.context,this.callback=n.callback,this.subscribe=n.subscribe??!1}else this.context=e,this.callback=t,this.subscribe=i??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new z(this.context,this.host,this.t,this.subscribe))}};var Ie=class{get value(){return this.o}set value(r){this.setValue(r)}setValue(r,e=!1){let t=e||!Object.is(r,this.o);this.o=r,t&&this.updateObservers()}constructor(r){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:t}]of this.subscriptions)e(this.o,t)},r!==void 0&&(this.value=r)}addCallback(r,e,t){if(!t)return void r(this.value);this.subscriptions.has(r)||this.subscriptions.set(r,{disposer:()=>{this.subscriptions.delete(r)},consumerHost:e});let{disposer:i}=this.subscriptions.get(r);r(this.value,i)}clearCallbacks(){this.subscriptions.clear()}};var st=class extends Event{constructor(r,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e}},ce=class extends Ie{constructor(r,e,t){super(e.context!==void 0?e.initialValue:t),this.onContextRequest=i=>{if(i.context!==this.context)return;let n=i.contextTarget??i.composedPath()[0];n!==this.host&&(i.stopPropagation(),this.addCallback(i.callback,n,i.subscribe))},this.onProviderRequest=i=>{if(i.context!==this.context||(i.contextTarget??i.composedPath()[0])===this.host)return;let n=new Set;for(let[o,{consumerHost:c}]of this.subscriptions)n.has(o)||(n.add(o),c.dispatchEvent(new z(this.context,c,o,!0)));i.stopPropagation()},this.host=r,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new st(this.context,this.host))}};function it({context:s}){return(r,e)=>{let t=new WeakMap;if(typeof e=="object")return{get(){return r.get.call(this)},set(i){return t.get(this).setValue(i),r.set.call(this,i)},init(i){return t.set(this,new ce(this,{context:s,initialValue:i})),i}};{r.constructor.addInitializer((o=>{t.set(o,new ce(o,{context:s}))}));let i=Object.getOwnPropertyDescriptor(r,e),n;if(i===void 0){let o=new WeakMap;n={get(){return o.get(this)},set(c){t.get(this).setValue(c),o.set(this,c)},configurable:!0,enumerable:!0}}else{let o=i.set;n={...i,set(c){t.get(this).setValue(c),o?.call(this,c)}}}return void Object.defineProperty(r,e,n)}}}function R({context:s,subscribe:r}){return(e,t)=>{typeof t=="object"?t.addInitializer((function(){new de(this,{context:s,callback:i=>{e.set.call(this,i)},subscribe:r})})):e.constructor.addInitializer((i=>{new de(i,{context:s,callback:n=>{i[t]=n},subscribe:r})}))}}var K=["used-by","depends-on","downstream","drivers"],nt={name:"discover"};function Wr(s){let[r="",e=""]=s.split("?",2),t=new URLSearchParams(e),i;try{i=r.split("/").filter(Boolean).map(decodeURIComponent)}catch{return nt}let[n,o,c]=i;if(i.length===0){let l=t.get("domain");return l?{name:"discover",domain:l}:nt}if(n==="admin"&&i.length===2&&(o==="sync"||o==="feed"))return{name:o};if(n==="curate"&&o&&i.length===2)return{name:"curate",id:o};if(n==="entity"&&o&&i.length===2)return{name:"entity",id:o};if(n==="entity"&&o&&i.length===3&&c==="relate"){let l=K.find(u=>u===t.get("lens"));return l?{name:"relate",id:o,lens:l}:{name:"relate",id:o}}return nt}function S(s){switch(s.name){case"discover":return s.domain?`/?${new URLSearchParams({domain:s.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(s.id)}`;case"relate":return`/entity/${encodeURIComponent(s.id)}/relate${s.lens?`?lens=${s.lens}`:""}`;case"curate":return`/curate/${encodeURIComponent(s.id)}`;case"sync":return"/admin/sync";case"feed":return"/admin/feed"}}var Le=class{constructor(r=window){this.win=r;this.listeners=new Set;this.onPopState=()=>this.show(this.address());this.current=this.address(),r.addEventListener("popstate",this.onPopState)}get route(){return this.current}navigate(r,{replace:e=!1}={}){this.win.history[e?"replaceState":"pushState"](null,"",S(r)),this.show(r)}subscribe(r){return this.listeners.add(r),()=>this.listeners.delete(r)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return Wr(this.win.location.pathname+this.win.location.search)}show(r){this.current=r;for(let e of this.listeners)e(r)}};var ot="erpl-navigate";function M(s,r){s.dispatchEvent(new CustomEvent(ot,{detail:{route:r},bubbles:!0,composed:!0}))}function T(s,r,e){r.button!==0||r.metaKey||r.ctrlKey||r.shiftKey||r.altKey||(r.preventDefault(),M(s,e))}var k=Symbol.for("erpl-adt-transport");var Jr=["ABAP","DDIC","CDS","BW"],Yr=s=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${tt`<path d=${s} />`}</svg>`,at={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},I=class extends g{constructor(){super(...arguments);this.route={name:"discover"};this.failure=""}updated(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.stats=void 0,this.types=void 0,this.failure="",!!e)try{let[t,i]=await Promise.all([e.stats(),e.objectTypes()]);if(e!==this.transport)return;this.stats=t,this.types=i}catch(t){if(e!==this.transport)return;this.failure=t instanceof Error?t.message:String(t)}}render(){let{route:e,stats:t}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${tt`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:at.discover,current:e.name==="entity"||e.name==="discover"&&!e.domain,count:t?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:at.sync,current:e.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:at.feed,current:e.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${Jr.map(i=>{let n=this.count(i);return this.link({name:"discover",domain:i},i,{current:e.name==="discover"&&e.domain===i,count:n,empty:n===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(t=>t.domain===e).reduce((t,i)=>t+i.count,0)}link(e,t,i){return a`<a
      href=${S(e)}
      class=${i.empty?"empty":""}
      aria-current=${i.current?"page":d}
      @click=${n=>T(this,n,e)}
    >
      ${i.icon?Yr(i.icon):d}
      <span class="label">${t}</span>
      ${i.count===void 0?d:a`<span class="count">${i.count}</span>`}
      ${i.extra??d}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return d;let t=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${t} title=${t}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return d;let{schemaVersion:e,cacheSyncedAt:t}=this.stats,i=[e?`schema v${e}`:"",t?`synced ${t.slice(11,16)}`:""].filter(Boolean);return i.length===0?d:a`<footer title=${t??d}>${i.join(" · ")}</footer>`}};I.styles=[$,y`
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
    `],p([R({context:k,subscribe:!0}),h({attribute:!1})],I.prototype,"transport",2),p([h({attribute:!1})],I.prototype,"route",2),p([f()],I.prototype,"stats",2),p([f()],I.prototype,"types",2),p([f()],I.prototype,"failure",2),I=p([x("erpl-sidebar")],I);var F={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},pe=s=>(...r)=>({_$litDirective$:s,values:r}),W=class{constructor(r){}get _$AU(){return this._$AM._$AU}_$AT(r,e,t){this._$Ct=r,this._$AM=e,this._$Ci=t}_$AS(r,e){return this.update(r,e)}update(r,e){return this.render(...e)}};var{I:Gr}=Dt,It=s=>s;var jt=s=>s.strings===void 0,Lt=()=>document.createComment(""),ue=(s,r,e)=>{let t=s._$AA.parentNode,i=r===void 0?s._$AB:r._$AA;if(e===void 0){let n=t.insertBefore(Lt(),i),o=t.insertBefore(Lt(),i);e=new Gr(n,o,s,s.options)}else{let n=e._$AB.nextSibling,o=e._$AM,c=o!==s;if(c){let l;e._$AQ?.(s),e._$AM=s,e._$AP!==void 0&&(l=s._$AU)!==o._$AU&&e._$AP(l)}if(n!==i||c){let l=e._$AA;for(;l!==n;){let u=It(l).nextSibling;It(t).insertBefore(l,i),l=u}}}return e},J=(s,r,e=s)=>(s._$AI(r,e),s),Qr={},me=(s,r=Qr)=>s._$AH=r,Ut=s=>s._$AH,je=s=>{s._$AR(),s._$AA.remove()};var lt=pe(class extends W{constructor(s){if(super(s),s.type!==F.PROPERTY&&s.type!==F.ATTRIBUTE&&s.type!==F.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!jt(s))throw Error("`live` bindings can only contain a single expression")}render(s){return s}update(s,[r]){if(r===_||r===d)return r;let e=s.element,t=s.name;if(s.type===F.PROPERTY){if(r===e[t])return _}else if(s.type===F.BOOLEAN_ATTRIBUTE){if(!!r===e.hasAttribute(t))return _}else if(s.type===F.ATTRIBUTE&&e.getAttribute(t)===r+"")return _;return me(s),r}});var Y=class extends g{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:d}
      </div>
      <slot name="actions"></slot>
    </div>`}};Y.styles=[$,y`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],p([h()],Y.prototype,"title",2),p([h()],Y.prototype,"subtitle",2),p([h({type:Boolean,reflect:!0})],Y.prototype,"entity",2),Y=p([x("erpl-page-header")],Y);var he=class extends g{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};he.styles=[$,y`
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
    `],p([h({reflect:!0})],he.prototype,"kind",2),he=p([x("erpl-pill")],he);var dt=["Public","Internal","Confidential"],Xr=["definition","owner","lob","confidentiality"],Zr=s=>dt.find(r=>r.toLowerCase()===s.toLowerCase())??s,es=s=>({definition:s.bizDefinition??"",owner:s.bizOwner??"",lob:s.bizLob??"",confidentiality:Zr(s.bizConfidentiality??"")}),Bt=s=>s instanceof Error?s.message:String(s),E=class extends g{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error=""}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:t}=this;if(this.entity=void 0,this.saving=!1,this.error="",!e||!t)return;let i=()=>e===this.transport&&t===this.entityId;try{let n=await e.getEntity(t);if(!i())return;n&&(this.initial=this.draft=es(n)),this.entity=n}catch(n){i()&&(this.error=Bt(n))}}changes(){let e={};for(let t of Xr){let i=this.draft[t].trim();i!==this.initial[t].trim()&&(e[t]=i)}return e}back(){M(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:t,entityId:i}=this,n=this.changes();if(!(!t||this.saving||Object.keys(n).length===0)){this.saving=!0,this.error="";try{await t.annotate(i,n),i===this.entityId&&this.back()}catch(o){i===this.entityId&&(this.error=`Save failed: ${Bt(o)}`)}finally{i===this.entityId&&(this.saving=!1)}}}edit(e){return t=>{this.draft={...this.draft,[e]:t.target.value}}}line(e,t){return a`<div>
      <label for=${e}>${t}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${lt(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,t=["",...dt,...e&&!dt.includes(e)?[e]:[]];return a`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit("confidentiality")}>
        ${t.map(i=>a`<option value=${i}>${i||"(unset)"}</option>`)}
      </select>
    </div>`}renderForm(){let e=Object.keys(this.changes()).length>0;return a`<form @submit=${this.save}>
      <div class="panel">
        <div>
          <label for="definition">Definition</label>
          <textarea
            id="definition"
            name="definition"
            rows="4"
            .value=${lt(this.draft.definition)}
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
    </form>`}render(){let{entity:e}=this,t=e?[e.domain,e.objectType,e.technicalName].join(" · "):"";return a`
      ${e?a`<erpl-page-header entity title=${e.displayName||e.technicalName} subtitle=${t}>
            </erpl-page-header>
            ${this.renderForm()}`:d}
      ${e===null?a`<p class="muted">Entity not found</p>`:d}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.transport&&this.entityId&&e===void 0&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};E.styles=[$,y`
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
    `],p([h({attribute:"entity-id"})],E.prototype,"entityId",2),p([R({context:k,subscribe:!0}),h({attribute:!1})],E.prototype,"transport",2),p([f()],E.prototype,"entity",2),p([f()],E.prototype,"initial",2),p([f()],E.prototype,"draft",2),p([f()],E.prototype,"saving",2),p([f()],E.prototype,"error",2),E=p([x("erpl-curate")],E);var Ue=pe(class extends W{constructor(){super(...arguments),this.key=d}render(s,r){return this.key=s,r}update(s,[r,e]){return r!==this.key&&(me(s),this.key=r),e}});var qt=(s,r,e)=>{let t=new Map;for(let i=r;i<=e;i++)t.set(s[i],i);return t},Ft=pe(class extends W{constructor(s){if(super(s),s.type!==F.CHILD)throw Error("repeat() can only be used in text expressions")}dt(s,r,e){let t;e===void 0?e=r:r!==void 0&&(t=r);let i=[],n=[],o=0;for(let c of s)i[o]=t?t(c,o):o,n[o]=e(c,o),o++;return{values:n,keys:i}}render(s,r,e){return this.dt(s,r,e).values}update(s,[r,e,t]){let i=Ut(s),{values:n,keys:o}=this.dt(r,e,t);if(!Array.isArray(i))return this.ut=o,n;let c=this.ut??=[],l=[],u,b,m=0,v=i.length-1,w=0,C=n.length-1;for(;m<=v&&w<=C;)if(i[m]===null)m++;else if(i[v]===null)v--;else if(c[m]===o[w])l[w]=J(i[m],n[w]),m++,w++;else if(c[v]===o[C])l[C]=J(i[v],n[C]),v--,C--;else if(c[m]===o[C])l[C]=J(i[m],n[C]),ue(s,l[C+1],i[m]),m++,C--;else if(c[v]===o[w])l[w]=J(i[v],n[w]),ue(s,i[m],i[v]),v--,w++;else if(u===void 0&&(u=qt(o,w,C),b=qt(c,m,v)),u.has(c[m]))if(u.has(c[v])){let U=b.get(o[w]),Ke=U!==void 0?i[U]:null;if(Ke===null){let vt=ue(s,i[m]);J(vt,n[w]),l[w]=vt}else l[w]=J(Ke,n[w]),ue(s,i[m],Ke),i[U]=null;w++}else je(i[v]),v--;else je(i[m]),m++;for(;w<=C;){let U=ue(s,l[C+1]);J(U,n[w]),l[w++]=U}for(;m<=v;){let U=i[m++];U!==null&&je(U)}return this.ut=o,me(s,l),_}});var L=class extends g{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let t=new Set(this.open);t.delete(e)||t.add(e),this.open=t}cells(e,t=""){return e.map((i,n)=>a`<div class="cell ${t}" style="flex-grow:${this.columns?.[n]??1}">${i}</div>`)}renderRow(e,t,i){let n=e.detail!==void 0&&e.detail!==null,o=n&&this.open.has(t),c=n?()=>this.toggle(t):e.onClick,l=u=>{u.target!==u.currentTarget||u.key!=="Enter"&&u.key!==" "||(u.preventDefault(),c?.())};return a`<div class="item">
      <div
        class="line row"
        role=${c?"button":d}
        tabindex=${c?"0":d}
        aria-expanded=${n?String(o):d}
        @click=${c??d}
        @keydown=${c?l:d}
      >
        ${i?a`<span class="chevron" aria-hidden="true">${n?o?"▾":"▸":""}</span>`:d}
        ${this.cells(e.cells)}
      </div>
      ${o?a`<div class="detail">${e.detail}</div>`:d}
    </div>`}render(){let e=this.rows.some(t=>t.detail!==void 0&&t.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${e?a`<span class="chevron"></span>`:d}
            ${this.cells(this.header.map(t=>t.toUpperCase()),"caps")}
          </div>`:d}
      ${Ft(this.rows,(t,i)=>t.id??`#${i}`,(t,i)=>this.renderRow(t,t.id??`#${i}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:d}
    `}};L.styles=[$,V,y`
      .line { display: flex; align-items: center; gap: var(--space-sm); min-height: 30px; padding: 5px 0; }
      .cell { flex-basis: 0; min-width: 0; overflow-wrap: anywhere; }
      .chevron { width: 12px; flex: none; color: var(--ink-subtle); }
      .head { border-bottom: 1px solid var(--line); }
      .item + .item { border-top: 1px solid var(--line); }
      .row[tabindex] { cursor: pointer; }
      .row[tabindex]:hover { background: var(--inset-bg); }
      .detail { background: var(--inset-bg); padding: var(--space-xs) var(--space-sm) var(--space-xs) 24px; }
      .empty { padding: var(--space-xs) 0; color: var(--ink-subtle); }
    `],p([h({attribute:!1})],L.prototype,"header",2),p([h({attribute:!1})],L.prototype,"rows",2),p([h({attribute:!1})],L.prototype,"columns",2),p([h({attribute:"empty-text"})],L.prototype,"emptyText",2),p([f()],L.prototype,"open",2),L=p([x("erpl-divided-table")],L);var fe=class extends g{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(e=>a`<dt class="muted">${e.label}</dt><dd class=${e.mono?"mono":""}>${e.value??""}</dd>`)}
    </dl>`}};fe.styles=[$,y`
      dl { display: grid; grid-template-columns: var(--kv-key-width, 160px) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
    `],p([h({attribute:!1})],fe.prototype,"entries",2),fe=p([x("erpl-kv-table")],fe);var ne=s=>s.filter(r=>r.value!==null&&r.value!==void 0&&r.value!=="");function Be(s,r){return s===null?null:s?r?`Yes (${r})`:"Yes":"No"}function ct(s){return s.constant!==null?`constant '${s.constant}'`:s.source??(s.isNull?"null":"")}function Ht(s){let r=Array.from({length:Math.max(s.leftFields.length,s.rightFields.length)},(t,i)=>`${s.leftFields[i]??"?"} = ${s.rightFields[i]??"?"}`).join(", "),e=Object.entries(s.properties).map(([t,i])=>`${t} ${i}`);return[r,...e].filter(Boolean).join(" · ")}function ve(s,r){return s?r?a`${s} (${r})`:s:null}function Vt(s,r){return[s.formula,s.constant!==null?`constant '${s.constant}'`:null,s.lookupObject!==null?a`${["lookup",s.lookupType].filter(Boolean).join(" ")} ${r(s.lookupObject)}`:null,[s.routineClass,s.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((t,i)=>a`${i?" · ":""}${t}`)}function zt(s){return[s.kind,[s.className,s.method].filter(Boolean).join("=>"),s.field].filter(Boolean).join(" · ")}function Kt(s,{block:r,name:e}){let t=ne([{label:"Type",value:s.type},{label:"Source",value:ve(e(s.sourceName),s.sourceType),mono:!0},{label:"Source system",value:s.sourceSystem,mono:!0},{label:"Target",value:ve(e(s.targetName),s.targetType),mono:!0},{label:"Update mode",value:s.updateMode},{label:"Semantic group",value:s.semanticGroup.join(", "),mono:!0},{label:"Filter routine",value:s.filterRoutine,mono:!0},...s.settings.map(([n,o])=>({label:n,value:o,mono:!0})),{label:"Program flow",value:s.flow.join(" → ")}]),i=s.filters.map((n,o)=>({id:`filter-${o}`,cells:[a`<span class="mono">${n.field}</span>`,a`<span class="mono">${n.condition}</span>`,n.selected?"Yes":""],detail:n.routine?a`<pre class="mono" style="margin:0;overflow-x:auto">${n.routine}</pre>`:void 0}));return[r("dtp","Data transfer process",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`),i.length?r("dtp-filters","Filters",a`<erpl-divided-table
          .header=${["Field","Selection","Selected"]}
          .columns=${[2,4,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}function Wt(s,{block:r}){let e=ne([{label:"Source system",value:s.sourceSystem,mono:!0},{label:"Type",value:s.type},{label:"Delta process",value:s.deltaProcess,mono:!0},{label:"Application component",value:s.applicationComponent,mono:!0},{label:"Adapter",value:s.adapter,mono:!0},...s.delta.map(([n,o])=>({label:n,value:o,mono:!0}))]),t=s.segments.map(n=>({id:n.id,cells:[a`<span class="mono">${n.id}</span>`,n.description,[n.psaVersion&&`PSA version ${n.psaVersion}`,(n.dateFrom||n.dateTo)&&`valid ${n.dateFrom??""} – ${n.dateTo??""}`,n.language&&`language ${n.language}`].filter(Boolean).join(" · ")]})),i=s.fields.map(n=>({id:n.name,cells:[a`<span class="mono">${n.name}</span>`,n.dataType,a`<span class="mono">${n.conversion}</span>`,n.transfer===null?"":n.transfer?"Yes":"No"]}));return[r("rsds","DataSource",a`<erpl-kv-table .entries=${e}></erpl-kv-table>`),t.length?r("segments","Segments",a`<erpl-divided-table
          .header=${["Segment","Description","Technical"]}
          .columns=${[1,2,4]}
          .rows=${t}
        ></erpl-divided-table>`):d,i.length?r("rsds-fields","Transfer and conversion",a`<erpl-divided-table
          .header=${["Field","Type","Conversion","Transfer"]}
          .columns=${[3,1,1,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}var ts={rows:"Rows",columns:"Columns",free:"Free"},rs={CharacteristicValue:"characteristic value",HierarchyNodes:"hierarchy nodes",Hierarchy:"hierarchy",Formula:"formula",Text:"text",SingleValue:"single value",SeveralSingleValues:"several single values",Interval:"interval",SelectionOption:"selection option",Optional:"optional",Mandatory:"mandatory",MandatoryWithInitial:"mandatory, initial allowed",UserEntry:"manual entry",SAPExit:"SAP exit",CustomerExit:"customer exit",ReplacementPath:"replacement path",Authorization:"authorization"},Jt=(...s)=>s.filter(Boolean).map(r=>rs[r]??r).join(" · "),oe=s=>a`<span class="mono">${s}</span>`,ss=(s,{name:r})=>({id:s.name,cells:[a`<div class="mono">${s.name}</div>${s.description?a`<div class="meta">${s.description}</div>`:d}`,oe(r(s.infoObject)),Jt(s.type,s.represents),Jt(s.inputType,s.processing),oe(s.defaults.join(", "))]});function Yt(s,r){let{block:e,name:t}=r,i=(n,o,c,l,u)=>u.length?e(n,o,a`<erpl-divided-table
          .header=${c}
          .columns=${l}
          .rows=${u}
        ></erpl-divided-table>`):d;return[e("query","Query",a`<erpl-kv-table
      .entries=${s.infoProvider?[{label:"Provider",value:t(s.infoProvider),mono:!0}]:[]}
    ></erpl-kv-table>`),i("axes","Rows, columns, free characteristics",["Axis","Characteristic","Description"],[1,3,4],s.characteristics.map(n=>({id:`${n.axis}/${n.name}`,cells:[ts[n.axis],oe(n.structure?n.name:t(n.name)),n.title]}))),i("filters","Filters and default values",["Characteristic","Selection","Kind"],[2,5,1],s.filters.map((n,o)=>({id:`${o}/${n.name}`,cells:[oe(t(n.name)),oe(n.condition),n.kind]}))),i("variables","Variables",["Variable","InfoObject","Type","Entry","Default"],[6,5,5,5,3],s.variables.map(n=>ss(n,r))),i("keyfigures","Key figures",["Key figure","Kind","Definition"],[6,3,10],s.keyFigures.map((n,o)=>({id:`${o}/${n.name}`,cells:[n.name,n.kind,oe(n.exception&&!n.definition?.includes("[exception")?`${n.definition??""} [exception: ${n.exception}]`:n.definition)]}))),i("conditions","Conditions and exceptions",["Name","Kind","Rule"],[3,2,4],s.conditions.map((n,o)=>({id:`${o}/${n.name}`,cells:[n.name,n.active?n.kind:`${n.kind} (inactive)`,oe(n.rules.join("; "))]})))]}var qe=()=>({refs:new Map,inputs:new Map});var is=new Set(["lineage","xref","elem-provider"]);async function Gt(s){let r=await s(),e=[...r.edges];for(;r.nextCursor!==null;)r=await s(r.nextCursor),e.push(...r.edges);return e}async function Qt(s,r){let e=qe(),{id:t,bw:i}=r,n=i&&(i.query||i.trfn||i.dtp);if(!i||!(i.infoObject||i.hcpr||n))return e;let o=async()=>{let l=await Gt(u=>s.edgesFrom(t,{maxResults:500,cursor:u}));for(let u of l)u.resolution==="resolved"&&u.toTechnicalName&&e.refs.set(u.toTechnicalName,u.toId)},c=async()=>{let l=await Gt(u=>s.whereUsed(t,{maxResults:500,cursor:u}));for(let u of l)u.fromTechnicalName&&(u.kind==="hcpr_input"?e.inputs.set(u.fromTechnicalName,u.fromId):n&&is.has(u.kind)&&e.refs.set(u.fromTechnicalName,u.fromId))};return await Promise.allSettled([o(),i.hcpr||n?c():Promise.resolve()]),e}var ns=200,os={NAV:"navigation",DIS:"display"},j=class extends g{constructor(){super(...arguments);this.references=qe();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:t}=this;if(this.references=qe(),!e||!t)return;let i=await Qt(t,e);e===this.entity&&t===this.transport&&(this.references=i)}name(e,t=this.references.refs){if(!e)return e;let i=t.get(e);if(!i)return e;let n={name:"entity",id:i};return a`<a href=${S(n)} @click=${o=>T(this,o,n)}>${e}</a>`}block(e,t,i){return a`<section data-block=${e}>
      <erpl-section-label .text=${t}></erpl-section-label>
      ${i}
    </section>`}unread(e){if(e.schemaComplete)return d;let t=Math.max(e.unknownPartsTotal,e.unknownParts.length),i=t?`${t} ${t===1?"part":"parts"} not read`:"Some parts not read",n=t-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${i} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul class="mono">${e.unknownParts.map(o=>a`<li>${o}</li>`)}</ul>
            ${n>0?a`<p class="meta">… and ${n} more</p>`:d}`:d}
    </div>`}infoObject(e){let t=e.stockCoverage,i=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),n=(u,b)=>({label:u,value:b&&this.name(b),mono:!0}),o=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:n("Reference characteristic",e.exceptionRefIobj),c=ne([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},o,n("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},n("Inflow",e.inflowIobj),n("Outflow",e.outflowIobj),n("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:t?.periods},{label:"Stock coverage calculation",value:t?.calculationType},n("Stock key figure",t?.stockKeyfigure??null),n("Demand key figure",t?.demandKeyfigure??null),{label:"Time granularity",value:t?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((u,b)=>a`${b?", ":""}${this.name(u)}`):null,mono:!0},{label:"Master data",value:Be(e.hasMasterData)},{label:"Texts",value:Be(e.hasTexts,i)},{label:"Hierarchies",value:Be(e.hasHierarchies,e.hierarchyTimeDependency)}]),l=e.attributes.map(u=>({id:u.name,cells:[a`<span class="mono">${this.name(u.name)}</span>`,[u.type&&(os[u.type]??u.type),u.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${u.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${c}></erpl-kv-table>`)}
      ${l.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${l}
          ></erpl-divided-table>`):d}
    `}nodes(e){let t=[...e.nodes];for(let{node:i}of e.inputs)t.some(n=>n.name===i)||t.push({name:i,type:null,isDefault:!1,joins:[]});return t.map(i=>{let n=e.inputs.filter(o=>o.node===i.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(e.mappings.filter(c=>c.node===i.name&&c.input===o.input).length)]}));return this.block(`node-${i.name}`,`${i.type??"node"} ${i.name}`,a`
        ${i.joins.map(o=>a`<p class="join mono">Join: ${Ht(o)}</p>`)}
        ${n.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${n}
            ></erpl-divided-table>`:d}
      `)})}mappings(e){if(!e.mappings.length)return d;let t=this.filter.trim().toLowerCase(),i=t?e.mappings.filter(l=>[l.target,ct(l),l.input,l.node].some(u=>u.toLowerCase().includes(t))):e.mappings,n=new Set(e.mappings.map(l=>l.node)).size>1,o=i.slice(0,ns).map(l=>({id:`${l.node}/${l.input}/${l.target}`,cells:[a`<span class="mono">${this.name(l.target)}</span>`,a`<span class="mono">← ${ct(l)}</span>`,a`<span class="mono muted">${l.input}</span>`,...n?[a`<span class="mono muted">${l.node}</span>`]:[]]})),c=i.length-o.length;return this.block("mappings","Mappings",a`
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
      ${c>0?a`<p class="meta">${c} more — narrow the filter.</p>`:d}
    `)}transformation(e){let t=ne([{label:"Source",value:ve(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:ve(this.name(e.targetName),e.targetType),mono:!0}]),i=e.rules.map((o,c)=>({id:`rule-${c}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${Vt(o,l=>this.name(l))}</span>`]})),n=e.routines.map((o,c)=>({id:`routine-${c}`,cells:[a`<span class="mono">${zt(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`)}
      ${i.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${i}
          ></erpl-divided-table>`):d}
      ${n.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${n}></erpl-divided-table>`):d}
    `}other(e){if(e.infoObject||e.adso||e.hcpr||e.trfn||e.query||e.dtp||e.rsds)return d;let t=Object.keys(e.raw).filter(i=>i!=="schema_complete"&&!i.startsWith("unknown_parts"));return t.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${t.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):d}render(){let e=this.entity?.bw;if(!e)return d;let t=e.adso?ne([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[],i={block:(n,o,c)=>this.block(n,o,c),name:n=>this.name(n)};return a`
      ${this.unread(e)}
      ${e.query?Yt(e.query,i):d}
      ${e.dtp?Kt(e.dtp,i):d}
      ${e.rsds?Wt(e.rsds,i):d}
      ${e.infoObject?this.infoObject(e.infoObject):d}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${t}></erpl-kv-table>`):d}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:d}
      ${e.trfn?this.transformation(e.trfn):d}
      ${this.other(e)}
    `}};j.styles=[$,y`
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
    `],p([h({attribute:!1})],j.prototype,"entity",2),p([R({context:k,subscribe:!0}),h({attribute:!1})],j.prototype,"transport",2),p([f()],j.prototype,"references",2),p([f()],j.prototype,"filter",2),p([f()],j.prototype,"showUnread",2),j=p([x("erpl-bw-section")],j);var pt=s=>typeof s=="object"&&s!==null&&!Array.isArray(s);var Xt=s=>Array.isArray(s)?s.filter(pt):[],H=s=>typeof s=="string"?s:null;function Fe(s,r){let e=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate()),t=Math.round((e(r)-e(s))/864e5);return t===0?"today":t===1?"yesterday":t>1&&t<=7?`${t} days ago`:new Date(e(s)).toISOString().slice(0,10)}function Zt(s){return["changed","added","removed","unchanged"].filter(e=>(s[e]??0)>0).map(e=>`${s[e]} ${e}`).join(" · ")||"No changes"}var as={uses:"uses",uses_iobj:"uses",unit_of:"Unit",exception_ref:"Exception aggregation reference",hcpr_input:"Input",reference:"Reference characteristic",noncumulative_flow:"Non-cumulative flow",trfn_lookup:"Lookup",lineage:"Data flow",xref:"Cross-reference","elem-provider":"Query provider",fk:"Foreign key"};function He(s){let r=s.replace(/[_-]+/g," ");return as[s]??r.charAt(0).toUpperCase()+r.slice(1)}var ls=7;function tr(s){if(!s)return null;let r=new Date(s.replace(" ","T"));return Number.isNaN(r.getTime())?null:r}function rr(s,r){let e=tr(s.extractedAt);return[s.domain,s.objectType,s.technicalName,e&&`extracted ${Fe(e,r)}`].filter(Boolean).join(" · ")}function sr(s,r){if(s.bw&&(!s.bw.schemaComplete||s.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(s.isCurated)return{kind:"success",label:"Curated"};let e=tr(s.extractedAt),t=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate());return e&&(t(r)-t(e))/864e5>ls?{kind:"neutral",label:"Stale"}:null}var ds=["Public","Internal","Confidential"];function cs(s){return ds.find(e=>e.toLowerCase()===s?.toLowerCase())??s}var ir=s=>s.filter(r=>!!r.value);function nr(s){return ir([{label:"Definition",value:s.bizDefinition},{label:"Owner",value:s.bizOwner},{label:"Line of business",value:s.bizLob},{label:"Confidentiality",value:cs(s.bizConfidentiality)},{label:"Curated by",value:s.bizCuratedBy},{label:"Curated at",value:s.bizCuratedAt?.slice(0,16)}])}function or(s){if(!s.dataType)return"";let r=s.notes?.precision,e=s.length??(typeof r=="number"?r:null);return e===null?s.dataType:`${s.dataType}(${s.decimals?`${e},${s.decimals}`:e})`}function ps(s){return pt(s)?[[s.low,s.high].filter(e=>e!==void 0&&e!=="").join(" – "),s.text].filter(Boolean).join(" "):String(s)}var us=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function ms(s){return s.annotations?s.annotations.map(String):Object.entries(s.notes??{}).filter(([r,e])=>!us.has(r)&&!(r==="info_object"&&e===s.name)).map(([r,e])=>`${r}: ${typeof e=="object"?JSON.stringify(e):e}`)}var er=s=>s.length?a`${s.map(r=>a`<div>${r}</div>`)}`:null;function ar(s){return ir([{label:"Check table",value:s.checkTable,mono:!0},{label:"Fixed values",value:er((s.fixedValues??[]).map(ps))},{label:"Aggregation",value:s.aggregation},{label:"Unit",value:s.unit,mono:!0},{label:"Exception aggregation",value:s.exceptionAggregation},{label:"Non-cumulative",value:s.nonCumulative?"Yes":null},{label:"Formula",value:s.formula,mono:!0},{label:"Source expression",value:s.sourceExpression,mono:!0},{label:"Annotations",value:er(ms(s)),mono:!0}])}var N=class extends g{constructor(){super(...arguments);this.entityId="";this.readOnly=!1;this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let t=this.renderRoot.querySelector(".more");t&&!e.composedPath().includes(t)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let t=await this.transport.getEntity(this.entityId);e===this.request&&(this.entity=t)}catch(t){e===this.request&&(this.failure=t instanceof Error?t.message:String(t))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,t){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,M(this,t)}}>${e}</button>`}link(e,t,i=""){return a`<a class=${i} href=${S(e)}
      @click=${n=>T(this,n,e)}>${t}</a>`}renderHeader(e,t){let i=sr(e,t);return a`<header>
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
      <div class="subtitle mono">${rr(e,t)}</div>
    </header>`}renderContext(e){let t=nr(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${t.length?a`<erpl-kv-table .entries=${t}></erpl-kv-table>`:a`<p class="muted">Not curated yet${this.readOnly?d:a` · ${this.link({name:"curate",id:e.id},"Add business context")}`}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return d;let t=e.fields.map(i=>{let n=ar(i);return{id:i.name,cells:[a`<span class="mono">${i.name}</span>${i.isKey?a` <span class="meta">key</span>`:d}`,i.role?.replace(/_/g," ")??"",a`<span class="mono">${or(i)}</span>`,i.description??""],detail:n.length?a`<erpl-kv-table .entries=${n}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${Ue(e.id,a`<erpl-divided-table .header=${["Name","Role","Type","Description"]}
          .columns=${[3,2,2,4]} .rows=${t}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.entity;if(e===void 0)return a`<p class="note">Loading…</p>`;if(e===null)return a`<p class="note">This entity is not in the catalog.</p>`;let t=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(e,t)} ${this.renderContext(e)}
      ${e.bw?a`<erpl-bw-section .entity=${e} .transport=${this.transport}></erpl-bw-section>`:d}
      ${this.renderFields(e)}
    </div>`}};N.styles=[$,y`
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
    `],p([h({attribute:"entity-id"})],N.prototype,"entityId",2),p([R({context:k,subscribe:!0}),h({attribute:!1})],N.prototype,"transport",2),p([h({attribute:"read-only",type:Boolean})],N.prototype,"readOnly",2),p([h({attribute:!1})],N.prototype,"now",2),p([f()],N.prototype,"entity",2),p([f()],N.prototype,"failure",2),p([f()],N.prototype,"menuOpen",2),N=p([x("erpl-entity-page")],N);var hs=new Set(["hcpr_input","lineage","field_mapping","xref","elem-provider"]);function ut(s){return hs.has(s.kind)||s.kind==="uses"&&s.fromObjectType!=="FUGR/FF"}var Re=s=>ut(s)?0:1;function Ve(s,r,e){let t=s==="depends-on";return[...r.filter(i=>ut(i)!==t).map(i=>({edge:i,side:"to"})),...e.filter(i=>ut(i)===t).map(i=>({edge:i,side:"from"}))]}function lr(s){let r=e=>H(e)?.slice(0,16);return[{label:"System",value:H(s.system_sid)},{label:s.domain==="BW"?"InfoArea":"Package",value:H(s.package_or_infoarea)},{label:"Changed by",value:H(s.changed_by)},{label:"Changed at",value:r(s.changed_at)},{label:"Extracted",value:r(s.extracted_at)}].filter(e=>!!e.value)}async function mt(s){let r=await s(),e=[...r.edges];for(;r.nextCursor!==null;)r=await s(r.nextCursor),e.push(...r.edges);return e}var dr=(s,r)=>s.name<r.name?-1:s.name>r.name?1:s.what<r.what?-1:s.what>r.what?1:0;function cr(s,r,e){let t=r==="from"?s.fromId:s.toId,i=r==="from"?s.fromTechnicalName:s.toTechnicalName,n=r==="from"?s.fromDisplayName:s.toDisplayName;return{id:i===null?null:t,name:i??t,what:e,title:i===null?"Not in the catalog":n&&n!==i?n:void 0,unsure:i===null}}function pr(s){return[...new Map(s.map(({edge:e,side:t})=>[`${t==="from"?e.fromId:e.toId} ${e.kind}`,{rank:Re(e),row:cr(e,t,He(e.kind))}])).values()].sort((e,t)=>e.rank-t.rank||dr(e.row,t.row)).map(({row:e})=>e)}function ur(s,r){let e=new Map;for(let t of s){let i=t.depth??1,n=e.get(t.toId);t.toId!==r&&(!n||i<(n.depth??1))&&e.set(t.toId,t)}return[...e.values()].map(t=>({edge:t,depth:t.depth??1})).map(({edge:t,depth:i})=>({depth:i,row:cr(t,"to",`${i} ${i===1?"hop":"hops"}`)})).sort((t,i)=>t.depth-i.depth||dr(t.row,i.row)).map(({row:t})=>t)}var mr=500,hr=3,fr=20,O=class extends g{constructor(){super(...arguments);this.entityId="";this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1;let{transport:t,entityId:i}=this;if(!t||!i)return;let n=async(l,u)=>{try{let b=await u();e===this.request&&(this.loaded={...this.loaded,[l]:b})}catch(b){let m=b instanceof Error?b.message:String(b);e===this.request&&(this.failures={...this.failures,[l]:m})}};n("provenance",async()=>lr(await t.callTool("catalog_get",{id:i})));let o=Promise.all([mt(l=>t.edgesFrom(i,{maxResults:mr,cursor:l})),mt(l=>t.whereUsed(i,{maxResults:mr,cursor:l}))]),c=async l=>pr(Ve(l,...await o));n("depends-on",()=>c("depends-on")),n("used-by",()=>c("used-by")),n("downstream",async()=>{let l=await t.lineage(i,{maxDepth:hr});return e===this.request&&(this.truncated=l.truncated),ur(l.chain,i)}),n("drivers",async()=>(await t.driverTree(i)).filter(l=>l.formula).map(l=>({id:null,name:l.name,what:l.formula,mono:!0})))}renderRow(e){let t=e.id===null?null:{name:"entity",id:e.id},i=t?a`<a class="name mono" href=${S(t)}
          @click=${n=>T(this,n,t)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"} ${e.unsure?"unsure":""}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line">${i}<span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:d}
    </li>`}renderList(e,t){if(!t.length)return a`<p class="muted">None</p>`;let i=this.expanded.has(e)||t.length<=fr;return a`<ul>${(i?t:t.slice(0,fr)).map(n=>this.renderRow(n))}</ul>
      ${i?d:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${t.length}</button>`}`}renderSection(e,t,i,n){let o=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${t}></erpl-section-label>
      ${o!==void 0?a`<p class="error" role="alert">Could not load: ${o}</p>`:i===void 0?a`<p class="muted">Loading…</p>`:n(i)}
    </section>`}renderRows(e,t){return this.renderSection(e,t,this.loaded[e],i=>this.renderList(e,i))}render(){if(!this.entityId||!this.transport)return d;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,t=>a`<erpl-kv-table .entries=${t}></erpl-kv-table>`)}
      ${this.renderRows("depends-on","Depends on")} ${this.renderRows("used-by","Used by")}
      ${this.renderSection("downstream","Downstream",this.loaded.downstream,t=>a`${this.renderList("downstream",t)}
          ${this.truncated?a`<p class="meta">The data flow continues beyond ${hr} hops.</p>`:d}`)}
      ${e?this.renderRows("drivers","Drivers"):d}`}};O.styles=[$,y`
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
    `],p([h({attribute:"entity-id"})],O.prototype,"entityId",2),p([R({context:k,subscribe:!0}),h({attribute:!1})],O.prototype,"transport",2),p([f()],O.prototype,"loaded",2),p([f()],O.prototype,"failures",2),p([f()],O.prototype,"expanded",2),p([f()],O.prototype,"truncated",2),O=p([x("erpl-entity-rail")],O);var fs=100,vs=50,gs=150,A=class extends g{constructor(){super(...arguments);this.selectedId="";this.domain="";this.query="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.error="";this.searches=0}willUpdate(e){e.has("transport")&&(this.types=void 0,this.listings=new Map,this.loadTree()),e.has("query")&&this.query&&(this.text=this.query.trim()),(e.has("transport")||e.has("domain")||e.has("query"))&&this.text&&this.runSearch()}disconnectedCallback(){super.disconnectedCallback(),clearTimeout(this.timer),this.timer=void 0}async attempt(e){this.error="";try{await e()}catch(t){this.error=t instanceof Error?t.message:String(t)}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[t,i]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=t,this.subtypes=i)})}loadRows(e,t){let i=this.transport;if(i)return this.attempt(async()=>{let n=this.listings.get(e),o=await i.search("",{...t,maxResults:fs,cursor:n?.nextCursor??void 0});i!==this.transport||this.listings.get(e)!==n||(this.listings=new Map(this.listings).set(e,{entities:[...n?.entities??[],...o.hits.map(c=>c.entity)],nextCursor:o.hasMore?o.nextCursor:null}))})}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let t=++this.searches,i=this.transport,n=this.text,o=e?this.hits:null;if(!n||!i){this.hits=null,this.error="";return}await this.attempt(async()=>{let c=await i.search(n,{domain:this.domain||void 0,maxResults:vs,cursor:o?.nextCursor??void 0});t===this.searches&&(this.hits={entities:[...o?.entities??[],...c.hits.map(l=>l.entity)],nextCursor:c.hasMore?c.nextCursor:null})})}onInput(){this.text=this.input.value.trim(),clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),gs)}toggle(e,t){let i=new Set(this.toggled);i.delete(e)||i.add(e),this.toggled=i,t&&i.has(e)&&!this.listings.has(e)&&t()}onKeyDown(e){let t=[...this.renderRoot.querySelectorAll("[data-item]")],i=e.composedPath()[0],n=t.indexOf(i),{key:o}=e;if(o==="ArrowDown")t[Math.min(n+1,t.length-1)]?.focus();else if(o==="ArrowUp"&&n>=0)(t[n-1]??this.input).focus();else if(o==="Enter"&&i===this.input)this.timer!==void 0?this.runSearch():this.hits?.entities[0]&&M(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&i.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&i.getAttribute("aria-expanded")==="true")i.click();else return;e.preventDefault()}renderRow(e,t){let i={name:"entity",id:e.id},n=e.displayName&&e.displayName!==e.technicalName;return a`<a
      class="item row level-${t}"
      data-item
      href=${S(i)}
      aria-current=${e.id===this.selectedId?"page":d}
      @click=${o=>T(this,o,i)}
    >
      <span class="mono">${e.technicalName}</span>
      ${n?a`<span class="meta" title=${e.displayName}>${e.displayName}</span>`:d}
    </a>`}renderMore(e,t){return a`<button class="item more level-${e}" data-item @click=${t}>Show more</button>`}renderNode(e,t,i,n,o,c){return a`<button
      class="item node level-${n}"
      data-item
      aria-expanded=${String(o)}
      @click=${()=>this.toggle(e,c)}
    >
      <span class="name">${t}</span><span class="meta">${i}</span>
    </button>`}renderListing(e,t,i,n){let o=this.listings.get(e);if(!o)return d;let c=n?o.entities.filter(n):o.entities;return a`${c.map(l=>this.renderRow(l,i))}
    ${o.nextCursor!==null?this.renderMore(i,()=>this.loadRows(e,t)):d}`}renderType({domain:e,objectType:t,count:i}){let n=`${e}/${t}`,o=this.toggled.has(n),c={domain:e,objectType:t},l=this.subtypes.filter(m=>m.domain===e&&m.objectType===t),u=i>l.reduce((m,v)=>m+v.count,0),b=u?()=>this.loadRows(n,c):void 0;return a`${this.renderNode(n,t,i,1,o,b)}
    ${o?a`${l.map(m=>{let v=`${n}/${m.objectSubtype}`,w={...c,objectSubtype:m.objectSubtype},C=this.toggled.has(v);return a`${this.renderNode(v,m.objectSubtype,m.count,2,C,()=>this.loadRows(v,w))}
          ${C?this.renderListing(v,w,3):d}`})}
        ${u?this.renderListing(n,c,2,m=>!m.objectSubtype):d}`:d}`}renderTree(){if(!this.types)return d;let e=this.types.filter(t=>!this.domain||t.domain===this.domain);return e.length?[...new Set(e.map(t=>t.domain))].map(t=>{let i=e.filter(c=>c.domain===t),n=!this.toggled.has(t),o=i.reduce((c,l)=>c+l.count,0);return a`${this.renderNode(t,t,o,0,n)}
      ${n?i.map(c=>this.renderType(c)):d}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderHits(e){return e.entities.length?a`${e.entities.map(t=>this.renderRow(t,0))}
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
            <a href=${S({name:"discover"})} @click=${e=>T(this,e,{name:"discover"})}>All domains</a>
          </div>`:d}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};A.styles=[$,y`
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
    `],p([h({attribute:"selected-id"})],A.prototype,"selectedId",2),p([h()],A.prototype,"domain",2),p([h()],A.prototype,"query",2),p([R({context:k,subscribe:!0}),h({attribute:!1})],A.prototype,"transport",2),p([f()],A.prototype,"types",2),p([f()],A.prototype,"subtypes",2),p([f()],A.prototype,"toggled",2),p([f()],A.prototype,"listings",2),p([f()],A.prototype,"text",2),p([f()],A.prototype,"hits",2),p([f()],A.prototype,"error",2),p([Mt("input")],A.prototype,"input",2),A=p([x("erpl-catalog-explorer")],A);var G=class extends g{constructor(){super(...arguments);this.selectedId="";this.domain=""}render(){return a`<erpl-catalog-explorer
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
      </div>`}};G.styles=[$,y`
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
    `],p([h({attribute:"selected-id"})],G.prototype,"selectedId",2),p([h()],G.prototype,"domain",2),p([R({context:k,subscribe:!0}),h({attribute:!1})],G.prototype,"transport",2),G=p([x("erpl-discover")],G);var gr=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],ze=(s,r)=>s<r?-1:s>r?1:0;function br(s){let r=new Map;for(let e of s){let t=H(e.package_or_infoarea);if(!t)continue;let i=H(e.domain)??"",n=i==="BW",o=H(e.system_sid)??"",c=`${n?"infoarea":"package"} ${o} ${t}`,l=r.get(c)??{key:c,name:t,infoarea:n,sid:o,domains:[],count:0};l.domains.includes(i)||(l.domains=[...l.domains,i].sort(ze)),l.count+=1,r.set(c,l)}return[...r.values()].sort((e,t)=>ze(e.domains[0],t.domains[0])||ze(e.name,t.name)||ze(e.sid,t.sid))}function yr(s){let r=s.next_cursor;return{hits:Xt(s.hits),next:s.has_more===!0&&typeof r=="number"?r:null}}var vr=s=>/^[\w./<>-]+$/.test(s)?s:`'${s.replaceAll("'","'\\''")}'`;function xr(s,r,e){let t=s.infoarea?"--infoarea":"--package";return`erpl-adt catalog build --sid ${vr(r||"<SID>")} ${t} ${vr(s.name)} --format ${e}`}var bs=500,D=class extends g{constructor(){super(...arguments);this.error="";this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let t=[],i;do{let n=yr(await e.callTool("catalog_search",{query:"",max_results:bs,cursor:i}));t.push(...n.hits),i=n.next??void 0}while(i!==void 0&&e===this.transport);e===this.transport&&(this.scopes=br(t))}catch(t){e===this.transport&&(this.error=t instanceof Error?t.message:String(t))}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,t){let i=new Set(e.map(n=>n.sid)).size>1;return a`<section>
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
            ${i?a`<span class="meta mono">${n.sid}</span>`:d}
          </label>`)}
      </div>
    </section>`}renderFormats(){return a`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${gr.map(e=>a`<label class="tile">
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
    </section>`}renderCommand(e){let t=e.sid||this.typedSid,i=xr(e,t,this.format),n=this.format==="openmetadata"&&!e.domains.some(o=>o==="DDIC"||o==="CDS");return a`<section>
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
              @input=${o=>{let c=o.target;this.typedSid=c.value.trim().toUpperCase(),this.copied="no"}}
            />
          </div>`}
      <div class="command">
        <code class="mono">${i}</code>
        <button type="button" ?disabled=${!t} @click=${()=>this.copy(i)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:d}
      ${n?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:d}
      <p class="note meta">
        Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let e=this.scopes,t=e?.find(i=>i.key===this.selected)??e?.[0];return a`
      <erpl-page-header title="Export" subtitle="Build a fresh feed from SAP with the command line"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${e&&t?[this.renderScopes(e,t),this.renderFormats(),this.renderCommand(t)]:d}
      ${e&&!t?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:d}
      ${this.transport&&!e&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};D.styles=[$,V,y`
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
    `],p([R({context:k,subscribe:!0}),h({attribute:!1})],D.prototype,"transport",2),p([f()],D.prototype,"scopes",2),p([f()],D.prototype,"error",2),p([f()],D.prototype,"selected",2),p([f()],D.prototype,"format",2),p([f()],D.prototype,"typedSid",2),p([f()],D.prototype,"copied",2),D=p([x("erpl-feed-export")],D);var ge=(s,r,e=!1)=>r?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${s}</span>`:a`<span class=${e?"mono":""}>${s}</span>`;function $r(s,r){return r==="from"?{id:s.fromId,name:s.fromTechnicalName,type:s.fromObjectType,label:s.fromDisplayName}:{id:s.toId,name:s.toTechnicalName,type:s.toObjectType,label:s.toDisplayName}}var wr=(s,r)=>s.resolution!==""&&s.resolution!=="resolved"||$r(s,r).name===null;function kr(s,r,e,t,i){let n=$r(s,r);return{id:s.id,cells:[ge(n.name??n.id,e,n.name!==null),ge(n.type??"",e),ge(n.name===null?"Not in the catalog":n.label??"",e),ge(t,e)],...n.name===null?{}:{onClick:()=>i(n.id)}}}function Cr(s,r){return{header:["Name","Type","Description","Relationship"],columns:[3,1,4,2],rows:[...s].sort((e,t)=>Re(e.edge)-Re(t.edge)).map(({edge:e,side:t})=>{let i=wr(e,t),n=e.resolution!==""&&e.resolution!=="resolved"?` · ${e.resolution}`:"";return kr(e,t,i,`${He(e.kind)}${n}`,r)})}}function Rr(s,r){let e=new Map,t=new Set;for(let i of s){let n=e.get(i.toId);(!n||(i.depth??0)<(n.depth??0))&&e.set(i.toId,i),wr(i,"to")||t.add(i.toId)}return{header:["Name","Type","Description","Hops"],columns:[3,1,4,2],rows:[...e.values()].sort((i,n)=>(i.depth??0)-(n.depth??0)).map(i=>({...kr(i,"to",!t.has(i.toId),String(i.depth??""),r),id:i.toId}))}}function Ar(s){return{header:["Field","Formula"],columns:[1,3],rows:s.map(r=>({id:r.name,cells:[ge(r.name,!1,!0),ge(r.formula,!1,!0)]}))}}var ht={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},drivers:{label:"Drivers",empty:"No calculated fields"}},ft=s=>s.out!==null||s.in!==null,_r=s=>s instanceof Error?s.message:String(s),P=class extends g{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.failure="";this.moreFailure="";this.loadingMore=!1;this.headerRequest=0;this.request=0}get current(){return K.includes(this.lens)?this.lens:"used-by"}willUpdate(e){let t=e.has("entityId")||e.has("transport");t&&this.loadEntity(),(t||e.has("lens"))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let t=await this.transport.getEntity(this.entityId);e===this.headerRequest&&(this.entity=t)}catch{}}async fetch(e,t){let i=this.entityId;switch(t){case"used-by":case"depends-on":return{lens:t,...await this.page(e,t)};case"downstream":return{lens:t,lineage:await e.lineage(i)};case"drivers":return{lens:t,fields:await e.driverTree(i)}}}async page(e,t,i){let n=this.entityId,o={edges:[],hasMore:!1,nextCursor:null},c=(b,m)=>m===null?Promise.resolve(o):b(m),l=i,u=[];do{let[b,m]=await Promise.all([c(v=>e.edgesFrom(n,v===void 0?{}:{cursor:v}),l?.out),c(v=>e.whereUsed(n,v===void 0?{}:{cursor:v}),l?.in)]);l={out:b.nextCursor,in:m.nextCursor},u=Ve(t,b.edges,m.edges)}while(!u.length&&ft(l));return{neighbors:u,next:l}}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,!(!this.transport||!this.entityId))try{let t=await this.fetch(this.transport,this.current);e===this.request&&(this.data=t)}catch(t){e===this.request&&(this.failure=_r(t))}}async loadMore(){let e=this.data;if(!this.transport||!e||!("neighbors"in e)||!ft(e.next)||this.loadingMore)return;let t=this.request;this.loadingMore=!0,this.moreFailure="";try{let i=await this.page(this.transport,e.lens,e.next);if(t!==this.request)return;this.data={lens:e.lens,neighbors:[...e.neighbors,...i.neighbors],next:i.next}}catch(i){t===this.request&&(this.moreFailure=_r(i))}t===this.request&&(this.loadingMore=!1)}show(e){this.lens=e,M(this,{name:"relate",id:this.entityId,lens:e})}async onTabKey(e){let t=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!t)return;e.preventDefault();let i=K[(K.indexOf(this.current)+t+K.length)%K.length];this.show(i),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return d;let t={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${S(t)} @click=${i=>T(this,i,t)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){let t=i=>M(this,{name:"entity",id:i});switch(e.lens){case"used-by":case"depends-on":return Cr(e.neighbors,t);case"downstream":return Rr(e.lineage.chain,t);case"drivers":return Ar(e.fields)}}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:d;let t=this.table(e);return a`
      ${Ue(e.lens,a`<erpl-divided-table .header=${t.header} .columns=${t.columns} .rows=${t.rows}
          empty-text=${ht[e.lens].empty}></erpl-divided-table>`)}
      ${e.lens==="downstream"&&e.lineage.truncated?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:d}
      ${"neighbors"in e&&ft(e.next)?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:d}
          </div>`:d}
    `}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar" role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
        ${K.map(t=>a`<button role="tab" aria-selected=${String(t===e)}
            tabindex=${t===e?"0":"-1"} @click=${()=>this.show(t)}>${ht[t].label}</button>`)}
      </div>
      <div role="tabpanel" aria-label=${ht[e].label}>${this.renderLens()}</div>
    `}};P.styles=[$,y`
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
    `],p([h({attribute:"entity-id"})],P.prototype,"entityId",2),p([h()],P.prototype,"lens",2),p([R({context:k,subscribe:!0}),h({attribute:!1})],P.prototype,"transport",2),p([f()],P.prototype,"entity",2),p([f()],P.prototype,"data",2),p([f()],P.prototype,"failure",2),p([f()],P.prototype,"moreFailure",2),p([f()],P.prototype,"loadingMore",2),P=p([x("erpl-relationships")],P);var Pr=s=>s.slice(0,16);function ys(s){let[r,e,t]=s.slice(0,10).split("-").map(Number);return!r||!e||!t?Pr(s):`${Fe(new Date(r,e-1,t),new Date)} ${s.slice(11,16)}`}function Sr(s,r){if(s==="ok"||s==="")return d;let e=s.charAt(0).toUpperCase()+s.slice(1);return a`<erpl-pill slot=${r??d} kind="warning">${e}</erpl-pill>`}var Tr=s=>s.finishedAt||s.startedAt,Q=class extends g{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[t,i]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:t,runs:i})}catch(t){e===this.transport&&(this.error=t instanceof Error?t.message:String(t))}}renderStrip(e){let t=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${t.map(([i,n,o])=>a`<div class="stat">
          <div class="caps">${i.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${n}</div>
        </div>`)}
    </div>`}renderRuns(e){let t=e.map(i=>({id:i.id,cells:[a`<span class="mono">${Pr(Tr(i))}</span>`,i.scope,a`<span class="muted">${i.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${Zt(i)}</span>${Sr(i.status)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[2,3,2,4]}
        .rows=${t}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${ys(Tr(e))} · ${e.scope}`:""}>
        ${e?Sr(e.status,"pill"):d}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:d}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};Q.styles=[$,V,y`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([R({context:k,subscribe:!0}),h({attribute:!1})],Q.prototype,"transport",2),p([f()],Q.prototype,"data",2),p([f()],Q.prototype,"error",2),Q=p([x("erpl-sync-status")],Q);var ae=class extends g{constructor(){super();this.route={name:"discover"};this.addEventListener(ot,e=>{e.stopPropagation(),this.router?.navigate(e.detail.route)})}connectedCallback(){super.connectedCallback(),this.router=new Le,this.route=this.router.route,this.router.subscribe(e=>this.route=e)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <main class=${e?"flush":""}>${this.view(this.route)}</main>`}view(e){switch(e.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${e.name==="entity"?e.id:""}
          domain=${e.name==="discover"&&e.domain||d}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${e.id} lens=${e.lens??"used-by"}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${e.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export></erpl-feed-export>`}}};ae.styles=[$,y`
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
    `],p([it({context:k}),h({attribute:!1})],ae.prototype,"transport",2),p([f()],ae.prototype,"route",2),ae=p([x("erpl-app-shell")],ae);
