var mi=Object.defineProperty;var hi=Object.getOwnPropertyDescriptor;var p=(t,n,e,r)=>{for(var i=r>1?void 0:r?hi(n,e):n,s=t.length-1,o;s>=0;s--)(o=t[s])&&(i=(r?o(n,e,i):o(i))||i);return r&&i&&mi(n,e,i),i};var dt=globalThis,pt=dt.ShadowRoot&&(dt.ShadyCSS===void 0||dt.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,Ut=Symbol(),vn=new WeakMap,Ge=class{constructor(n,e,r){if(this._$cssResult$=!0,r!==Ut)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=n,this.t=e}get styleSheet(){let n=this.o,e=this.t;if(pt&&n===void 0){let r=e!==void 0&&e.length===1;r&&(n=vn.get(e)),n===void 0&&((this.o=n=new CSSStyleSheet).replaceSync(this.cssText),r&&vn.set(e,n))}return n}toString(){return this.cssText}},yn=t=>new Ge(typeof t=="string"?t:t+"",void 0,Ut),_=(t,...n)=>{let e=t.length===1?t[0]:n.reduce((r,i,s)=>r+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(i)+t[s+1],t[0]);return new Ge(e,t,Ut)},xn=(t,n)=>{if(pt)t.adoptedStyleSheets=n.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of n){let r=document.createElement("style"),i=dt.litNonce;i!==void 0&&r.setAttribute("nonce",i),r.textContent=e.cssText,t.appendChild(r)}},qt=pt?t=>t:t=>t instanceof CSSStyleSheet?(n=>{let e="";for(let r of n.cssRules)e+=r.cssText;return yn(e)})(t):t;var{is:gi,defineProperty:fi,getOwnPropertyDescriptor:bi,getOwnPropertyNames:vi,getOwnPropertySymbols:yi,getPrototypeOf:xi}=Object,ut=globalThis,wn=ut.trustedTypes,wi=wn?wn.emptyScript:"",$i=ut.reactiveElementPolyfillSupport,Qe=(t,n)=>t,Ye={toAttribute(t,n){switch(n){case Boolean:t=t?wi:null;break;case Object:case Array:t=t==null?t:JSON.stringify(t)}return t},fromAttribute(t,n){let e=t;switch(n){case Boolean:e=t!==null;break;case Number:e=t===null?null:Number(t);break;case Object:case Array:try{e=JSON.parse(t)}catch{e=null}}return e}},mt=(t,n)=>!gi(t,n),$n={attribute:!0,type:String,converter:Ye,reflect:!1,useDefault:!1,hasChanged:mt};Symbol.metadata??=Symbol("metadata"),ut.litPropertyMetadata??=new WeakMap;var ee=class extends HTMLElement{static addInitializer(n){this._$Ei(),(this.l??=[]).push(n)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(n,e=$n){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(n)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(n,e),!e.noAccessor){let r=Symbol(),i=this.getPropertyDescriptor(n,r,e);i!==void 0&&fi(this.prototype,n,i)}}static getPropertyDescriptor(n,e,r){let{get:i,set:s}=bi(this.prototype,n)??{get(){return this[e]},set(o){this[e]=o}};return{get:i,set(o){let l=i?.call(this);s?.call(this,o),this.requestUpdate(n,l,r)},configurable:!0,enumerable:!0}}static getPropertyOptions(n){return this.elementProperties.get(n)??$n}static _$Ei(){if(this.hasOwnProperty(Qe("elementProperties")))return;let n=xi(this);n.finalize(),n.l!==void 0&&(this.l=[...n.l]),this.elementProperties=new Map(n.elementProperties)}static finalize(){if(this.hasOwnProperty(Qe("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(Qe("properties"))){let e=this.properties,r=[...vi(e),...yi(e)];for(let i of r)this.createProperty(i,e[i])}let n=this[Symbol.metadata];if(n!==null){let e=litPropertyMetadata.get(n);if(e!==void 0)for(let[r,i]of e)this.elementProperties.set(r,i)}this._$Eh=new Map;for(let[e,r]of this.elementProperties){let i=this._$Eu(e,r);i!==void 0&&this._$Eh.set(i,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(n){let e=[];if(Array.isArray(n)){let r=new Set(n.flat(1/0).reverse());for(let i of r)e.unshift(qt(i))}else n!==void 0&&e.push(qt(n));return e}static _$Eu(n,e){let r=e.attribute;return r===!1?void 0:typeof r=="string"?r:typeof n=="string"?n.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(n=>this.enableUpdating=n),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(n=>n(this))}addController(n){(this._$EO??=new Set).add(n),this.renderRoot!==void 0&&this.isConnected&&n.hostConnected?.()}removeController(n){this._$EO?.delete(n)}_$E_(){let n=new Map,e=this.constructor.elementProperties;for(let r of e.keys())this.hasOwnProperty(r)&&(n.set(r,this[r]),delete this[r]);n.size>0&&(this._$Ep=n)}createRenderRoot(){let n=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return xn(n,this.constructor.elementStyles),n}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(n=>n.hostConnected?.())}enableUpdating(n){}disconnectedCallback(){this._$EO?.forEach(n=>n.hostDisconnected?.())}attributeChangedCallback(n,e,r){this._$AK(n,r)}_$ET(n,e){let r=this.constructor.elementProperties.get(n),i=this.constructor._$Eu(n,r);if(i!==void 0&&r.reflect===!0){let s=(r.converter?.toAttribute!==void 0?r.converter:Ye).toAttribute(e,r.type);this._$Em=n,s==null?this.removeAttribute(i):this.setAttribute(i,s),this._$Em=null}}_$AK(n,e){let r=this.constructor,i=r._$Eh.get(n);if(i!==void 0&&this._$Em!==i){let s=r.getPropertyOptions(i),o=typeof s.converter=="function"?{fromAttribute:s.converter}:s.converter?.fromAttribute!==void 0?s.converter:Ye;this._$Em=i;let l=o.fromAttribute(e,s.type);this[i]=l??this._$Ej?.get(i)??l,this._$Em=null}}requestUpdate(n,e,r,i=!1,s){if(n!==void 0){let o=this.constructor;if(i===!1&&(s=this[n]),r??=o.getPropertyOptions(n),!((r.hasChanged??mt)(s,e)||r.useDefault&&r.reflect&&s===this._$Ej?.get(n)&&!this.hasAttribute(o._$Eu(n,r))))return;this.C(n,e,r)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(n,e,{useDefault:r,reflect:i,wrapped:s},o){r&&!(this._$Ej??=new Map).has(n)&&(this._$Ej.set(n,o??e??this[n]),s!==!0||o!==void 0)||(this._$AL.has(n)||(this.hasUpdated||r||(e=void 0),this._$AL.set(n,e)),i===!0&&this._$Em!==n&&(this._$Eq??=new Set).add(n))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let n=this.scheduleUpdate();return n!=null&&await n,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[i,s]of this._$Ep)this[i]=s;this._$Ep=void 0}let r=this.constructor.elementProperties;if(r.size>0)for(let[i,s]of r){let{wrapped:o}=s,l=this[i];o!==!0||this._$AL.has(i)||l===void 0||this.C(i,void 0,s,l)}}let n=!1,e=this._$AL;try{n=this.shouldUpdate(e),n?(this.willUpdate(e),this._$EO?.forEach(r=>r.hostUpdate?.()),this.update(e)):this._$EM()}catch(r){throw n=!1,this._$EM(),r}n&&this._$AE(e)}willUpdate(n){}_$AE(n){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(n)),this.updated(n)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(n){return!0}update(n){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(n){}firstUpdated(n){}};ee.elementStyles=[],ee.shadowRootOptions={mode:"open"},ee[Qe("elementProperties")]=new Map,ee[Qe("finalized")]=new Map,$i?.({ReactiveElement:ee}),(ut.reactiveElementVersions??=[]).push("2.1.2");var Vt=globalThis,kn=t=>t,ht=Vt.trustedTypes,_n=ht?ht.createPolicy("lit-html",{createHTML:t=>t}):void 0,Jt="$lit$",te=`lit$${Math.random().toFixed(9).slice(2)}$`,Kt="?"+te,ki=`<${Kt}>`,we=document,Xe=()=>we.createComment(""),et=t=>t===null||typeof t!="object"&&typeof t!="function",Wt=Array.isArray,En=t=>Wt(t)||typeof t?.[Symbol.iterator]=="function",Ht=`[ 	
\f\r]`,Ze=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,Cn=/-->/g,Tn=/>/g,ye=RegExp(`>|${Ht}(?:([^\\s"'>=/]+)(${Ht}*=${Ht}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),Sn=/'/g,Rn=/"/g,On=/^(?:script|style|textarea|title)$/i,Gt=t=>(n,...e)=>({_$litType$:t,strings:n,values:e}),a=Gt(1),nt=Gt(2),ho=Gt(3),q=Symbol.for("lit-noChange"),d=Symbol.for("lit-nothing"),An=new WeakMap,xe=we.createTreeWalker(we,129);function Pn(t,n){if(!Wt(t)||!t.hasOwnProperty("raw"))throw Error("invalid template strings array");return _n!==void 0?_n.createHTML(n):n}var Mn=(t,n)=>{let e=t.length-1,r=[],i,s=n===2?"<svg>":n===3?"<math>":"",o=Ze;for(let l=0;l<e;l++){let c=t[l],m,f,g=-1,h=0;for(;h<c.length&&(o.lastIndex=h,f=o.exec(c),f!==null);)h=o.lastIndex,o===Ze?f[1]==="!--"?o=Cn:f[1]!==void 0?o=Tn:f[2]!==void 0?(On.test(f[2])&&(i=RegExp("</"+f[2],"g")),o=ye):f[3]!==void 0&&(o=ye):o===ye?f[0]===">"?(o=i??Ze,g=-1):f[1]===void 0?g=-2:(g=o.lastIndex-f[2].length,m=f[1],o=f[3]===void 0?ye:f[3]==='"'?Rn:Sn):o===Rn||o===Sn?o=ye:o===Cn||o===Tn?o=Ze:(o=ye,i=void 0);let x=o===ye&&t[l+1].startsWith("/>")?" ":"";s+=o===Ze?c+ki:g>=0?(r.push(m),c.slice(0,g)+Jt+c.slice(g)+te+x):c+te+(g===-2?l:x)}return[Pn(t,s+(t[e]||"<?>")+(n===2?"</svg>":n===3?"</math>":"")),r]},tt=class t{constructor({strings:n,_$litType$:e},r){let i;this.parts=[];let s=0,o=0,l=n.length-1,c=this.parts,[m,f]=Mn(n,e);if(this.el=t.createElement(m,r),xe.currentNode=this.el.content,e===2||e===3){let g=this.el.content.firstChild;g.replaceWith(...g.childNodes)}for(;(i=xe.nextNode())!==null&&c.length<l;){if(i.nodeType===1){if(i.hasAttributes())for(let g of i.getAttributeNames())if(g.endsWith(Jt)){let h=f[o++],x=i.getAttribute(g).split(te),w=/([.?@])?(.*)/.exec(h);c.push({type:1,index:s,name:w[2],strings:x,ctor:w[1]==="."?ft:w[1]==="?"?bt:w[1]==="@"?vt:ke}),i.removeAttribute(g)}else g.startsWith(te)&&(c.push({type:6,index:s}),i.removeAttribute(g));if(On.test(i.tagName)){let g=i.textContent.split(te),h=g.length-1;if(h>0){i.textContent=ht?ht.emptyScript:"";for(let x=0;x<h;x++)i.append(g[x],Xe()),xe.nextNode(),c.push({type:2,index:++s});i.append(g[h],Xe())}}}else if(i.nodeType===8)if(i.data===Kt)c.push({type:2,index:s});else{let g=-1;for(;(g=i.data.indexOf(te,g+1))!==-1;)c.push({type:7,index:s}),g+=te.length-1}s++}}static createElement(n,e){let r=we.createElement("template");return r.innerHTML=n,r}};function $e(t,n,e=t,r){if(n===q)return n;let i=r!==void 0?e._$Co?.[r]:e._$Cl,s=et(n)?void 0:n._$litDirective$;return i?.constructor!==s&&(i?._$AO?.(!1),s===void 0?i=void 0:(i=new s(t),i._$AT(t,e,r)),r!==void 0?(e._$Co??=[])[r]=i:e._$Cl=i),i!==void 0&&(n=$e(t,i._$AS(t,n.values),i,r)),n}var gt=class{constructor(n,e){this._$AV=[],this._$AN=void 0,this._$AD=n,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(n){let{el:{content:e},parts:r}=this._$AD,i=(n?.creationScope??we).importNode(e,!0);xe.currentNode=i;let s=xe.nextNode(),o=0,l=0,c=r[0];for(;c!==void 0;){if(o===c.index){let m;c.type===2?m=new je(s,s.nextSibling,this,n):c.type===1?m=new c.ctor(s,c.name,c.strings,this,n):c.type===6&&(m=new yt(s,this,n)),this._$AV.push(m),c=r[++l]}o!==c?.index&&(s=xe.nextNode(),o++)}return xe.currentNode=we,i}p(n){let e=0;for(let r of this._$AV)r!==void 0&&(r.strings!==void 0?(r._$AI(n,r,e),e+=r.strings.length-2):r._$AI(n[e])),e++}},je=class t{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(n,e,r,i){this.type=2,this._$AH=d,this._$AN=void 0,this._$AA=n,this._$AB=e,this._$AM=r,this.options=i,this._$Cv=i?.isConnected??!0}get parentNode(){let n=this._$AA.parentNode,e=this._$AM;return e!==void 0&&n?.nodeType===11&&(n=e.parentNode),n}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(n,e=this){n=$e(this,n,e),et(n)?n===d||n==null||n===""?(this._$AH!==d&&this._$AR(),this._$AH=d):n!==this._$AH&&n!==q&&this._(n):n._$litType$!==void 0?this.$(n):n.nodeType!==void 0?this.T(n):En(n)?this.k(n):this._(n)}O(n){return this._$AA.parentNode.insertBefore(n,this._$AB)}T(n){this._$AH!==n&&(this._$AR(),this._$AH=this.O(n))}_(n){this._$AH!==d&&et(this._$AH)?this._$AA.nextSibling.data=n:this.T(we.createTextNode(n)),this._$AH=n}$(n){let{values:e,_$litType$:r}=n,i=typeof r=="number"?this._$AC(n):(r.el===void 0&&(r.el=tt.createElement(Pn(r.h,r.h[0]),this.options)),r);if(this._$AH?._$AD===i)this._$AH.p(e);else{let s=new gt(i,this),o=s.u(this.options);s.p(e),this.T(o),this._$AH=s}}_$AC(n){let e=An.get(n.strings);return e===void 0&&An.set(n.strings,e=new tt(n)),e}k(n){Wt(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,r,i=0;for(let s of n)i===e.length?e.push(r=new t(this.O(Xe()),this.O(Xe()),this,this.options)):r=e[i],r._$AI(s),i++;i<e.length&&(this._$AR(r&&r._$AB.nextSibling,i),e.length=i)}_$AR(n=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);n!==this._$AB;){let r=kn(n).nextSibling;kn(n).remove(),n=r}}setConnected(n){this._$AM===void 0&&(this._$Cv=n,this._$AP?.(n))}},ke=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(n,e,r,i,s){this.type=1,this._$AH=d,this._$AN=void 0,this.element=n,this.name=e,this._$AM=i,this.options=s,r.length>2||r[0]!==""||r[1]!==""?(this._$AH=Array(r.length-1).fill(new String),this.strings=r):this._$AH=d}_$AI(n,e=this,r,i){let s=this.strings,o=!1;if(s===void 0)n=$e(this,n,e,0),o=!et(n)||n!==this._$AH&&n!==q,o&&(this._$AH=n);else{let l=n,c,m;for(n=s[0],c=0;c<s.length-1;c++)m=$e(this,l[r+c],e,c),m===q&&(m=this._$AH[c]),o||=!et(m)||m!==this._$AH[c],m===d?n=d:n!==d&&(n+=(m??"")+s[c+1]),this._$AH[c]=m}o&&!i&&this.j(n)}j(n){n===d?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,n??"")}},ft=class extends ke{constructor(){super(...arguments),this.type=3}j(n){this.element[this.name]=n===d?void 0:n}},bt=class extends ke{constructor(){super(...arguments),this.type=4}j(n){this.element.toggleAttribute(this.name,!!n&&n!==d)}},vt=class extends ke{constructor(n,e,r,i,s){super(n,e,r,i,s),this.type=5}_$AI(n,e=this){if((n=$e(this,n,e,0)??d)===q)return;let r=this._$AH,i=n===d&&r!==d||n.capture!==r.capture||n.once!==r.once||n.passive!==r.passive,s=n!==d&&(r===d||i);i&&this.element.removeEventListener(this.name,this,r),s&&this.element.addEventListener(this.name,this,n),this._$AH=n}handleEvent(n){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,n):this._$AH.handleEvent(n)}},yt=class{constructor(n,e,r){this.element=n,this.type=6,this._$AN=void 0,this._$AM=e,this.options=r}get _$AU(){return this._$AM._$AU}_$AI(n){$e(this,n)}},jn={M:Jt,P:te,A:Kt,C:1,L:Mn,R:gt,D:En,V:$e,I:je,H:ke,N:bt,U:vt,B:ft,F:yt},_i=Vt.litHtmlPolyfillSupport;_i?.(tt,je),(Vt.litHtmlVersions??=[]).push("3.3.3");var Dn=(t,n,e)=>{let r=e?.renderBefore??n,i=r._$litPart$;if(i===void 0){let s=e?.renderBefore??null;r._$litPart$=i=new je(n.insertBefore(Xe(),s),s,void 0,e??{})}return i._$AI(t),i};var Qt=globalThis,k=class extends ee{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let n=super.createRenderRoot();return this.renderOptions.renderBefore??=n.firstChild,n}update(n){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(n),this._$Do=Dn(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return q}};k._$litElement$=!0,k.finalized=!0,Qt.litElementHydrateSupport?.({LitElement:k});var Ci=Qt.litElementPolyfillSupport;Ci?.({LitElement:k});(Qt.litElementVersions??=[]).push("4.2.2");var T=t=>(n,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(t,n)}):customElements.define(t,n)};var Ti={attribute:!0,type:String,converter:Ye,reflect:!1,hasChanged:mt},Si=(t=Ti,n,e)=>{let{kind:r,metadata:i}=e,s=globalThis.litPropertyMetadata.get(i);if(s===void 0&&globalThis.litPropertyMetadata.set(i,s=new Map),r==="setter"&&((t=Object.create(t)).wrapped=!0),s.set(e.name,t),r==="accessor"){let{name:o}=e;return{set(l){let c=n.get.call(this);n.set.call(this,l),this.requestUpdate(o,c,t,!0,l)},init(l){return l!==void 0&&this.C(o,void 0,t,l),l}}}if(r==="setter"){let{name:o}=e;return function(l){let c=this[o];n.call(this,l),this.requestUpdate(o,c,t,!0,l)}}throw Error("Unsupported decorator location: "+r)};function v(t){return(n,e)=>typeof e=="object"?Si(t,n,e):((r,i,s)=>{let o=i.hasOwnProperty(s);return i.constructor.createProperty(s,r),o?Object.getOwnPropertyDescriptor(i,s):void 0})(t,n,e)}function y(t){return v({...t,state:!0,attribute:!1})}var _e=(t,n,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof n!="object"&&Object.defineProperty(t,n,e),e);function Nn(t,n){return(e,r,i)=>{let s=o=>o.renderRoot?.querySelector(t)??null;if(n){let{get:o,set:l}=typeof r=="object"?e:i??(()=>{let c=Symbol();return{get(){return this[c]},set(m){this[c]=m}}})();return _e(e,r,{get(){let c=o.call(this);return c===void 0&&(c=s(this),(c!==null||this.hasUpdated)&&l.call(this,c)),c}})}return _e(e,r,{get(){return s(this)}})}}var S=_`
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
`,oe=_`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var Ce=class extends k{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};Ce.styles=[S,oe,_`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],p([v()],Ce.prototype,"text",2),p([v({type:Boolean,reflect:!0,attribute:"on-sidebar"})],Ce.prototype,"onSidebar",2),Ce=p([T("erpl-section-label")],Ce);var ae=class extends Event{constructor(n,e,r,i){super("context-request",{bubbles:!0,composed:!0}),this.context=n,this.contextTarget=e,this.callback=r,this.subscribe=i??!1}};var De=class{constructor(n,e,r,i){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(s,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=s,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(s,o)),this.unsubscribe=o},this.host=n,e.context!==void 0){let s=e;this.context=s.context,this.callback=s.callback,this.subscribe=s.subscribe??!1}else this.context=e,this.callback=r,this.subscribe=i??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new ae(this.context,this.host,this.t,this.subscribe))}};var xt=class{get value(){return this.o}set value(n){this.setValue(n)}setValue(n,e=!1){let r=e||!Object.is(n,this.o);this.o=n,r&&this.updateObservers()}constructor(n){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:r}]of this.subscriptions)e(this.o,r)},n!==void 0&&(this.value=n)}addCallback(n,e,r){if(!r)return void n(this.value);this.subscriptions.has(n)||this.subscriptions.set(n,{disposer:()=>{this.subscriptions.delete(n)},consumerHost:e});let{disposer:i}=this.subscriptions.get(n);n(this.value,i)}clearCallbacks(){this.subscriptions.clear()}};var Yt=class extends Event{constructor(n,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=n,this.contextTarget=e}},Ne=class extends xt{constructor(n,e,r){super(e.context!==void 0?e.initialValue:r),this.onContextRequest=i=>{if(i.context!==this.context)return;let s=i.contextTarget??i.composedPath()[0];s!==this.host&&(i.stopPropagation(),this.addCallback(i.callback,s,i.subscribe))},this.onProviderRequest=i=>{if(i.context!==this.context||(i.contextTarget??i.composedPath()[0])===this.host)return;let s=new Set;for(let[o,{consumerHost:l}]of this.subscriptions)s.has(o)||(s.add(o),l.dispatchEvent(new ae(this.context,l,o,!0)));i.stopPropagation()},this.host=n,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new Yt(this.context,this.host))}};function Zt({context:t}){return(n,e)=>{let r=new WeakMap;if(typeof e=="object")return{get(){return n.get.call(this)},set(i){return r.get(this).setValue(i),n.set.call(this,i)},init(i){return r.set(this,new Ne(this,{context:t,initialValue:i})),i}};{n.constructor.addInitializer((o=>{r.set(o,new Ne(o,{context:t}))}));let i=Object.getOwnPropertyDescriptor(n,e),s;if(i===void 0){let o=new WeakMap;s={get(){return o.get(this)},set(l){r.get(this).setValue(l),o.set(this,l)},configurable:!0,enumerable:!0}}else{let o=i.set;s={...i,set(l){r.get(this).setValue(l),o?.call(this,l)}}}return void Object.defineProperty(n,e,s)}}}function P({context:t,subscribe:n}){return(e,r)=>{typeof r=="object"?r.addInitializer((function(){new De(this,{context:t,callback:i=>{e.set.call(this,i)},subscribe:n})})):e.constructor.addInitializer((i=>{new De(i,{context:t,callback:s=>{i[r]=s},subscribe:n})}))}}var le=["used-by","depends-on","upstream","downstream","lineage","drivers"],en=["graph","table"],Xt={name:"discover"};function Ai(t){let[n="",e=""]=t.split("?",2),r=new URLSearchParams(e),i;try{i=n.split("/").filter(Boolean).map(decodeURIComponent)}catch{return Xt}let[s,o,l]=i;if(i.length===0){let c=r.get("domain");return c?{name:"discover",domain:c}:Xt}if(s==="admin"&&i.length===2&&o==="sync")return{name:o};if(s==="admin"&&i.length===2&&o==="feed"){let c=r.get("entity");return c?{name:o,entity:c}:{name:o}}if(s==="curate"&&o&&i.length===2)return{name:"curate",id:o};if(s==="entity"&&o&&i.length===2)return{name:"entity",id:o};if(s==="entity"&&o&&i.length===3&&l==="relate"){let c=le.find(f=>f===r.get("lens")),m=en.find(f=>f===r.get("view"));return{name:"relate",id:o,...c&&{lens:c},...m&&{view:m}}}return Xt}function j(t){switch(t.name){case"discover":return t.domain?`/?${new URLSearchParams({domain:t.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(t.id)}`;case"relate":{let n=new URLSearchParams({...t.lens&&{lens:t.lens},...t.view&&{view:t.view}}).toString();return`/entity/${encodeURIComponent(t.id)}/relate${n&&`?${n}`}`}case"curate":return`/curate/${encodeURIComponent(t.id)}`;case"sync":return"/admin/sync";case"feed":return t.entity?`/admin/feed?${new URLSearchParams({entity:t.entity})}`:"/admin/feed"}}var Ln=t=>{let n=t?.erpl;return typeof n=="number"?n:void 0},wt=class{constructor(n=window){this.win=n;this.listeners=new Set;this.confirmed=!1;this.onPopState=n=>{let e=Ln(n.state);if(this.undoing){let{then:c}=this.undoing;this.undoing=void 0,c?.();return}let r=this.address(),i=e===void 0?0:e-this.at,s=this.confirmed;this.confirmed=!1;let o=()=>{this.confirmed=!0,this.win.history.go(i)};!s&&this.blocks?.(r,()=>{i?this.undoing?this.undoing.then=o:o():this.navigate(r)})?i?(this.undoing={},this.win.history.go(-i)):this.write("pushState",++this.at,j(this.current)):(this.at=e??this.at,this.show(r))};this.current=this.address();let e=Ln(n.history.state);this.at=e??0,e===void 0&&this.write("replaceState",this.at),n.addEventListener("popstate",this.onPopState)}guard(n){this.blocks=n}write(n,e,r){let i={...this.win.history.state,erpl:e};this.win.history[n](i,"",r)}get route(){return this.current}navigate(n,{replace:e=!1}={}){e||(this.at+=1),this.write(e?"replaceState":"pushState",this.at,j(n)),this.show(n)}subscribe(n){return this.listeners.add(n),()=>this.listeners.delete(n)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return Ai(this.win.location.pathname+this.win.location.search)}show(n){this.current=n;for(let e of this.listeners)e(n)}};var Ei=/^(\d{4}-\d\d-\d\d)[ T](\d\d:\d\d(?::\d\d(?:\.\d+)?)?)Z?$/;function Te(t){let n=Ei.exec(t??"");if(!n)return null;let e=new Date(`${n[1]}T${n[2].slice(0,8)}Z`);return Number.isNaN(e.getTime())?null:e}var $t=t=>String(t).padStart(2,"0");function Oi(t){return new Intl.DateTimeFormat("en-GB",{timeZoneName:"short"}).formatToParts(t).find(e=>e.type==="timeZoneName")?.value??""}function rt(t){let n=Te(t);return n?`${$t(n.getHours())}:${$t(n.getMinutes())} ${Oi(n)}`:t??""}function ne(t){let n=Te(t);return n?`${`${n.getFullYear()}-${$t(n.getMonth()+1)}-${$t(n.getDate())}`} ${rt(t)}`:t??""}function kt(t,n){let e=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate()),r=Math.round((e(n)-e(t))/864e5);return r===0?"today":r===1?"yesterday":r>1&&r<=7?`${r} days ago`:new Date(e(t)).toISOString().slice(0,10)}function In(t){return["changed","added","removed","unchanged"].filter(e=>(t[e]??0)>0).map(e=>`${t[e]} ${e}`).join(" · ")||"No changes"}var Pi={uses:"uses",uses_iobj:"uses",unit_of:"Unit",exception_ref:"Exception aggregation reference",hcpr_input:"Input",reference:"Reference characteristic",noncumulative_flow:"Non-cumulative flow",trfn_lookup:"Lookup",lineage:"Data flow",xref:"Cross-reference","elem-provider":"Query provider",fk:"Foreign key"};function Bn(t){let n=t.replace(/[_-]+/g," ");return Pi[t]??n.charAt(0).toUpperCase()+n.slice(1)}var tn="erpl-navigate";function H(t,n){t.dispatchEvent(new CustomEvent(tn,{detail:{route:n},bubbles:!0,composed:!0}))}function L(t,n,e){n.button!==0||n.metaKey||n.ctrlKey||n.shiftKey||n.altKey||(n.preventDefault(),H(t,e))}var E=Symbol.for("erpl-adt-transport");var Mi=["ABAP","DDIC","CDS","BW"],ji=t=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${nt`<path d=${t} />`}</svg>`,nn={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},G=class extends k{constructor(){super(...arguments);this.route={name:"discover"};this.failure="";this.request=0;this.onFocus=()=>void this.load()}connectedCallback(){super.connectedCallback(),window.addEventListener("focus",this.onFocus)}disconnectedCallback(){window.removeEventListener("focus",this.onFocus),super.disconnectedCallback()}updated(e){e.has("transport")&&(this.stats=void 0,this.types=void 0,this.failure=""),(e.has("transport")||e.has("route"))&&this.load()}async load(){let e=this.transport,r=++this.request;if(e)try{let[i,s]=await Promise.all([e.stats(),e.objectTypes()]);if(r!==this.request)return;this.stats=i,this.types=s,this.failure=""}catch(i){if(r!==this.request)return;this.failure=i instanceof Error?i.message:String(i)}}render(){let{route:e,stats:r}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${nt`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:nn.discover,current:e.name==="entity"||e.name==="discover"&&!e.domain,count:r?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:nn.sync,current:e.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:nn.feed,current:e.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${Mi.map(i=>{let s=this.count(i);return this.link({name:"discover",domain:i},i,{current:e.name==="discover"&&e.domain===i,count:s,empty:s===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(r=>r.domain===e).reduce((r,i)=>r+i.count,0)}link(e,r,i){return a`<a
      href=${j(e)}
      class=${i.empty?"empty":""}
      aria-current=${i.current?"page":d}
      @click=${s=>L(this,s,e)}
    >
      ${i.icon?ji(i.icon):d}
      <span class="label">${r}</span>
      ${i.count===void 0?d:a`<span class="count">${i.count}</span>`}
      ${i.extra??d}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return d;let r=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${r} title=${r}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return d;let{systemSid:e,systemSids:r,schemaVersion:i,cacheSyncedAt:s}=this.stats,o=[e??(r.length>1?`${r.length} systems`:""),i?`schema v${i}`:"",s?`synced ${rt(s)}`:""].filter(Boolean);return o.length===0?d:a`<footer title=${s?ne(s):d}>${o.join(" · ")}</footer>`}};G.styles=[S,_`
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
    `],p([P({context:E,subscribe:!0}),v({attribute:!1})],G.prototype,"transport",2),p([v({attribute:!1})],G.prototype,"route",2),p([y()],G.prototype,"stats",2),p([y()],G.prototype,"types",2),p([y()],G.prototype,"failure",2),G=p([T("erpl-sidebar")],G);var it="erpl-adt-ui.";function ot(t,n,e){return Math.round(Math.max(n,Math.min(t,e)))}function st(t,n){try{return t(n??globalThis.localStorage)}catch{return}}function Di(t,n){let e=st(r=>r.getItem(it+t),n);return e&&/^[1-9]\d{0,4}$/.test(e)?Number(e):void 0}var Ni={ArrowLeft:"ArrowRight",ArrowRight:"ArrowLeft",ArrowDown:"ArrowUp"};function zn(t,{shift:n,grows:e,size:r,min:i,max:s}){if(t==="Home")return i;if(t==="End")return ot(s,i,s);let o=n?50:10;if(t===e)return ot(r+o,i,s);if(t===Ni[e])return ot(r-o,i,s)}var re=class{constructor(n){this.spec=n;this.listeners=new Set;this.wanted=Di(n.name),this.collapsed=st(e=>e.getItem(`${it}collapsed.${n.name}`))==="1"}subscribe(n){return this.listeners.add(n),()=>this.listeners.delete(n)}changed(){for(let n of this.listeners)n()}get min(){return this.spec.min}get max(){return Math.max(this.spec.min,Math.round(this.spec.max()))}get size(){let n=this.wanted??this.spec.initial;return n===void 0?void 0:ot(n,this.min,this.max)}set(n,e=!0){this.wanted=ot(n,this.min,this.max),e&&st(r=>r.setItem(it+this.spec.name,String(this.wanted))),this.changed()}reset(){this.wanted=void 0,st(n=>n.removeItem(it+this.spec.name)),this.collapse(!1)}collapse(n){this.collapsed=n;let e=`${it}collapsed.${this.spec.name}`;st(r=>n?r.setItem(e,"1"):r.removeItem(e)),this.changed()}};var V=class extends k{constructor(){super(...arguments);this.label="";this.pane="before";this.collapsible="";this.dragging=!1}connectedCallback(){super.connectedCallback(),this.follow()}disconnectedCallback(){this.unsubscribe?.(),this.unsubscribe=void 0,super.disconnectedCallback()}willUpdate(e){e.has("panel")&&this.follow()}follow(){this.unsubscribe?.(),this.unsubscribe=this.panel?.subscribe(()=>this.requestUpdate())}get grows(){return this.pane==="above"?"ArrowDown":this.pane==="before"?"ArrowRight":"ArrowLeft"}current(){return this.panel?.size??this.now??this.panel?.min??0}at(e){return this.pane==="above"?e.clientY:e.clientX}down(e){if(e.button!==0||!this.panel)return;e.preventDefault(),e.currentTarget.setPointerCapture?.(e.pointerId);let i=this.panel.collapsed?this.panel.min:this.current();this.drag={pointer:e.pointerId,from:this.at(e),size:i,moved:!1},this.dragging=!0}move(e){let r=this.drag;if(!r||e.pointerId!==r.pointer||!this.panel)return;let i=this.at(e)-r.from;!i&&!r.moved||(r.moved=!0,this.panel.collapsed&&this.panel.collapse(!1),this.panel.set(r.size+(this.pane==="after"?-i:i),!1))}up(e){let r=this.drag;!r||e.pointerId!==r.pointer||(this.drag=void 0,this.dragging=!1,r.moved&&this.panel&&this.panel.set(this.current()))}key(e){let r=this.panel;if(!r||e.altKey||e.ctrlKey||e.metaKey)return;if(e.key==="Enter"){e.preventDefault(),r.reset();return}let i=zn(e.key,{shift:e.shiftKey,grows:this.grows,size:this.current(),min:r.min,max:r.max});i!==void 0&&(e.preventDefault(),r.collapsed?r.collapse(!1):r.set(i))}renderToggle(e){if(!this.collapsible)return d;let r=`${e.collapsed?"Expand":"Collapse"} ${this.collapsible}`,i=this.pane==="before"!==e.collapsed;return a`<button type="button" aria-label=${r} title=${r} aria-expanded=${String(!e.collapsed)}
      @click=${()=>e.collapse(!e.collapsed)}>
      <svg viewBox="0 0 10 10" aria-hidden="true">${nt`<path d=${i?"M6.5 1.5L3 5l3.5 3.5":"M3.5 1.5L7 5L3.5 8.5"} />`}</svg>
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
      ${this.renderToggle(e)}`}};V.styles=[S,_`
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
    `],p([v({attribute:!1})],V.prototype,"panel",2),p([v()],V.prototype,"label",2),p([v({reflect:!0})],V.prototype,"pane",2),p([v()],V.prototype,"collapsible",2),p([v({attribute:!1})],V.prototype,"now",2),p([v({attribute:!1})],V.prototype,"limit",2),p([y()],V.prototype,"dragging",2),V=p([T("erpl-splitter")],V);var ie={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},Le=t=>(...n)=>({_$litDirective$:t,values:n}),ce=class{constructor(n){}get _$AU(){return this._$AM._$AU}_$AT(n,e,r){this._$Ct=n,this._$AM=e,this._$Ci=r}_$AS(n,e){return this.update(n,e)}update(n,e){return this.render(...e)}};var{I:Li}=jn,Fn=t=>t;var qn=t=>t.strings===void 0,Un=()=>document.createComment(""),Ie=(t,n,e)=>{let r=t._$AA.parentNode,i=n===void 0?t._$AB:n._$AA;if(e===void 0){let s=r.insertBefore(Un(),i),o=r.insertBefore(Un(),i);e=new Li(s,o,t,t.options)}else{let s=e._$AB.nextSibling,o=e._$AM,l=o!==t;if(l){let c;e._$AQ?.(t),e._$AM=t,e._$AP!==void 0&&(c=t._$AU)!==o._$AU&&e._$AP(c)}if(s!==i||l){let c=e._$AA;for(;c!==s;){let m=Fn(c).nextSibling;Fn(r).insertBefore(c,i),c=m}}}return e},de=(t,n,e=t)=>(t._$AI(n,e),t),Ii={},Be=(t,n=Ii)=>t._$AH=n,Hn=t=>t._$AH,_t=t=>{t._$AR(),t._$AA.remove()};var rn=Le(class extends ce{constructor(t){if(super(t),t.type!==ie.PROPERTY&&t.type!==ie.ATTRIBUTE&&t.type!==ie.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!qn(t))throw Error("`live` bindings can only contain a single expression")}render(t){return t}update(t,[n]){if(n===q||n===d)return n;let e=t.element,r=t.name;if(t.type===ie.PROPERTY){if(n===e[r])return q}else if(t.type===ie.BOOLEAN_ATTRIBUTE){if(!!n===e.hasAttribute(r))return q}else if(t.type===ie.ATTRIBUTE&&e.getAttribute(r)===n+"")return q;return Be(t),n}});var Ct="erpl-entity",pe="erpl-title";function Se(t,n,e){t.dispatchEvent(new CustomEvent(n,{detail:e,bubbles:!0,composed:!0}))}var ue=class extends k{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:d}
      </div>
      <slot name="actions"></slot>
    </div>`}};ue.styles=[S,_`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],p([v()],ue.prototype,"title",2),p([v()],ue.prototype,"subtitle",2),p([v({type:Boolean,reflect:!0})],ue.prototype,"entity",2),ue=p([T("erpl-page-header")],ue);var ze=class extends k{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};ze.styles=[S,_`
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
    `],p([v({reflect:!0})],ze.prototype,"kind",2),ze=p([T("erpl-pill")],ze);var Tt=["Public","Internal","Confidential"],St=t=>Tt.find(n=>n.toLowerCase()===t.toLowerCase())??t;var me=t=>t instanceof Error?t.message:String(t);var Bi=["definition","owner","lob","confidentiality"],zi=t=>({definition:t.bizDefinition??"",owner:t.bizOwner??"",lob:t.bizLob??"",confidentiality:St(t.bizConfidentiality??"")}),J=class extends k{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error="";this.saved=!1;this.onUnload=e=>{this.dirty&&e.preventDefault()}}get dirty(){return!this.saved&&!!this.entity&&Object.keys(this.changes()).length>0}connectedCallback(){super.connectedCallback(),window.addEventListener("beforeunload",this.onUnload)}disconnectedCallback(){window.removeEventListener("beforeunload",this.onUnload),super.disconnectedCallback()}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:r}=this;if(this.entity=void 0,this.saved=!1,this.saving=!1,this.error="",!e||!r)return;let i=()=>e===this.transport&&r===this.entityId;try{let s=await e.getEntity(r);if(!i())return;s&&(this.initial=this.draft=zi(s)),this.entity=s,s&&Se(this,pe,{title:s.technicalName})}catch(s){i()&&(this.error=me(s))}}changes(){let e={};for(let r of Bi){let i=this.draft[r].trim();i!==this.initial[r].trim()&&(e[r]=i)}return e}back(){H(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:r,entityId:i}=this,s=this.changes();if(!(!r||this.saving||Object.keys(s).length===0)){this.saving=!0,this.error="";try{await r.annotate(i,s),i===this.entityId&&(this.saved=!0,this.back())}catch(o){i===this.entityId&&(this.error=`Save failed: ${me(o)}`)}finally{i===this.entityId&&(this.saving=!1)}}}edit(e){return r=>{this.draft={...this.draft,[e]:r.target.value}}}line(e,r){return a`<div>
      <label for=${e}>${r}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${rn(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,r=["",...Tt,...e&&!Tt.includes(e)?[e]:[]];return a`<div>
      <label for="confidentiality">Confidentiality</label>
      <select id="confidentiality" name="confidentiality" @change=${this.edit("confidentiality")}>
        ${r.map(i=>a`<option value=${i}>${i||"(unset)"}</option>`)}
      </select>
    </div>`}renderForm(){let e=Object.keys(this.changes()).length>0;return a`<form @submit=${this.save}>
      <fieldset class="panel" ?disabled=${this.saving}>
        <div>
          <label for="definition">Definition</label>
          <textarea
            id="definition"
            name="definition"
            rows="4"
            .value=${rn(this.draft.definition)}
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
    </form>`}render(){let{entity:e}=this,r=e?[e.domain,e.objectType,e.technicalName].join(" · "):"";return a`
      ${e?a`<erpl-page-header entity title=${e.displayName||e.technicalName} subtitle=${r}>
            </erpl-page-header>
            ${this.renderForm()}`:d}
      ${e===null?a`<p class="muted">Entity not found</p>`:d}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.transport&&this.entityId&&e===void 0&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};J.styles=[S,_`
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
    `],p([v({attribute:"entity-id"})],J.prototype,"entityId",2),p([P({context:E,subscribe:!0}),v({attribute:!1})],J.prototype,"transport",2),p([y()],J.prototype,"entity",2),p([y()],J.prototype,"initial",2),p([y()],J.prototype,"draft",2),p([y()],J.prototype,"saving",2),p([y()],J.prototype,"error",2),J=p([T("erpl-curate")],J);var Rt=Le(class extends ce{constructor(){super(...arguments),this.key=d}render(t,n){return this.key=t,n}update(t,[n,e]){return n!==this.key&&(Be(t),this.key=n),e}});var Vn=(t,n,e)=>{let r=new Map;for(let i=n;i<=e;i++)r.set(t[i],i);return r},Jn=Le(class extends ce{constructor(t){if(super(t),t.type!==ie.CHILD)throw Error("repeat() can only be used in text expressions")}dt(t,n,e){let r;e===void 0?e=n:n!==void 0&&(r=n);let i=[],s=[],o=0;for(let l of t)i[o]=r?r(l,o):o,s[o]=e(l,o),o++;return{values:s,keys:i}}render(t,n,e){return this.dt(t,n,e).values}update(t,[n,e,r]){let i=Hn(t),{values:s,keys:o}=this.dt(n,e,r);if(!Array.isArray(i))return this.ut=o,s;let l=this.ut??=[],c=[],m,f,g=0,h=i.length-1,x=0,w=s.length-1;for(;g<=h&&x<=w;)if(i[g]===null)g++;else if(i[h]===null)h--;else if(l[g]===o[x])c[x]=de(i[g],s[x]),g++,x++;else if(l[h]===o[w])c[w]=de(i[h],s[w]),h--,w--;else if(l[g]===o[w])c[w]=de(i[g],s[w]),Ie(t,c[w+1],i[g]),g++,w--;else if(l[h]===o[x])c[x]=de(i[h],s[x]),Ie(t,i[g],i[h]),h--,x++;else if(m===void 0&&(m=Vn(o,x,w),f=Vn(l,g,h)),m.has(l[g]))if(m.has(l[h])){let O=f.get(o[x]),W=O!==void 0?i[O]:null;if(W===null){let se=Ie(t,i[g]);de(se,s[x]),c[x]=se}else c[x]=de(W,s[x]),Ie(t,i[g],W),i[O]=null;x++}else _t(i[h]),h--;else _t(i[g]),g++;for(;x<=w;){let O=Ie(t,c[w+1]);de(O,s[x]),c[x++]=O}for(;g<=h;){let O=i[g++];O!==null&&_t(O)}return this.ut=o,Be(t,c),q}});var Q=class extends k{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let r=new Set(this.open);r.delete(e)||r.add(e),this.open=r}cells(e,r=""){return e.map((i,s)=>a`<div class="cell ${r}" style="flex-grow:${this.columns?.[s]??1}">${i}</div>`)}renderRow(e,r,i){let s=e.detail!==void 0&&e.detail!==null,o=s&&this.open.has(r),l=s?()=>this.toggle(r):e.onClick,c=m=>{m.target!==m.currentTarget||m.key!=="Enter"&&m.key!==" "||(m.preventDefault(),l?.())};return a`<div class="item">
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
      ${Jn(this.rows,(r,i)=>r.id??`#${i}`,(r,i)=>this.renderRow(r,r.id??`#${i}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:d}
    `}};Q.styles=[S,oe,_`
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
    `],p([v({attribute:!1})],Q.prototype,"header",2),p([v({attribute:!1})],Q.prototype,"rows",2),p([v({attribute:!1})],Q.prototype,"columns",2),p([v({attribute:"empty-text"})],Q.prototype,"emptyText",2),p([y()],Q.prototype,"open",2),Q=p([T("erpl-divided-table")],Q);var Fe=class extends k{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(e=>a`<dt class="muted">${e.label}</dt><dd class="${e.mono?"mono":""} ${e.multiline?"multiline":""}">${e.value??""}</dd>`)}
    </dl>`}};Fe.styles=[S,_`
      dl { display: grid; grid-template-columns: var(--kv-key-width, minmax(0, min(160px, 40%))) minmax(0, 1fr);
        margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: break-word; hyphens: auto; }
      dd.mono, dd .mono { overflow-wrap: anywhere; hyphens: manual; }
      .multiline { white-space: pre-wrap; }
    `],p([v({attribute:!1})],Fe.prototype,"entries",2),Fe=p([T("erpl-kv-table")],Fe);var Re=t=>t.filter(n=>n.value!==null&&n.value!==void 0&&n.value!=="");function At(t,n){return t===null?null:t?n?`Yes (${n})`:"Yes":"No"}function sn(t){return t.constant!==null?`constant '${t.constant}'`:t.source??(t.isNull?"null":"")}function Kn(t){let n=Array.from({length:Math.max(t.leftFields.length,t.rightFields.length)},(r,i)=>`${t.leftFields[i]??"?"} = ${t.rightFields[i]??"?"}`).join(", "),e=Object.entries(t.properties).map(([r,i])=>`${r} ${i}`);return[n,...e].filter(Boolean).join(" · ")}function Ue(t,n){return t?n?a`${t} (${n})`:t:null}function Wn(t,n){return[t.formula,t.constant!==null?`constant '${t.constant}'`:null,t.lookupObject!==null?a`${["lookup",t.lookupType].filter(Boolean).join(" ")} ${n(t.lookupObject)}`:null,[t.routineClass,t.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((r,i)=>a`${i?" · ":""}${r}`)}function Gn(t){return[t.kind,[t.className,t.method].filter(Boolean).join("=>"),t.field].filter(Boolean).join(" · ")}function Qn(t,{block:n,name:e}){let r=Re([{label:"Type",value:t.type},{label:"Source",value:Ue(e(t.sourceName),t.sourceType),mono:!0},{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Target",value:Ue(e(t.targetName),t.targetType),mono:!0},{label:"Update mode",value:t.updateMode},{label:"Semantic group",value:t.semanticGroup.join(", "),mono:!0},{label:"Filter routine",value:t.filterRoutine,mono:!0},...t.settings.map(([s,o])=>({label:s,value:o,mono:!0})),{label:"Program flow",value:t.flow.join(" → ")}]),i=t.filters.map((s,o)=>({id:`filter-${o}`,cells:[a`<span class="mono">${s.field}</span>`,a`<span class="mono">${s.condition}</span>`,s.selected?"Yes":""],detail:s.routine?a`<pre class="mono" style="margin:0;overflow-x:auto">${s.routine}</pre>`:void 0}));return[n("dtp","Data transfer process",a`<erpl-kv-table .entries=${r}></erpl-kv-table>`),i.length?n("dtp-filters","Filters",a`<erpl-divided-table
          .header=${["Field","Selection","Selected"]}
          .columns=${[2,4,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}function Yn(t,{block:n}){let e=Re([{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Type",value:t.type},{label:"Delta process",value:t.deltaProcess,mono:!0},{label:"Application component",value:t.applicationComponent,mono:!0},{label:"Adapter",value:t.adapter,mono:!0},...t.delta.map(([s,o])=>({label:s,value:o,mono:!0}))]),r=t.segments.map(s=>({id:s.id,cells:[a`<span class="mono">${s.id}</span>`,s.description,[s.psaVersion&&`PSA version ${s.psaVersion}`,(s.dateFrom||s.dateTo)&&`valid ${s.dateFrom??""} – ${s.dateTo??""}`,s.language&&`language ${s.language}`].filter(Boolean).join(" · ")]})),i=t.fields.map(s=>({id:s.name,cells:[a`<span class="mono">${s.name}</span>`,s.dataType,a`<span class="mono">${s.conversion}</span>`,s.transfer===null?"":s.transfer?"Yes":"No"]}));return[n("rsds","DataSource",a`<erpl-kv-table .entries=${e}></erpl-kv-table>`),r.length?n("segments","Segments",a`<erpl-divided-table
          .header=${["Segment","Description","Technical"]}
          .columns=${[1,2,4]}
          .rows=${r}
        ></erpl-divided-table>`):d,i.length?n("rsds-fields","Transfer and conversion",a`<erpl-divided-table
          .header=${["Field","Type","Conversion","Transfer"]}
          .columns=${[3,1,1,1]}
          .rows=${i}
        ></erpl-divided-table>`):d]}var Fi={rows:"Rows",columns:"Columns",free:"Free"},Ui={CharacteristicValue:"characteristic value",HierarchyNodes:"hierarchy nodes",Hierarchy:"hierarchy",Formula:"formula",Text:"text",SingleValue:"single value",SeveralSingleValues:"several single values",Interval:"interval",SelectionOption:"selection option",Optional:"optional",Mandatory:"mandatory",MandatoryWithInitial:"mandatory, initial allowed",UserEntry:"manual entry",SAPExit:"SAP exit",CustomerExit:"customer exit",ReplacementPath:"replacement path",Authorization:"authorization"},Zn=(...t)=>t.filter(Boolean).map(n=>Ui[n]??n).join(" · "),qi={good:"--success-dot",critical:"--warning-dot",bad:"--danger"},Hi=({rank:t,severity:n,range:e})=>a`<div>
  <span aria-hidden="true" style="display:inline-block;width:8px;height:8px;margin-right:6px;border-radius:50%;
    background:var(${qi[n??""]??"--ink-subtle"})"></span>Level ${t??"?"}${n?` (${n})`:""}: ${e}</div>`,Ae=t=>a`<span class="mono">${t}</span>`,Vi=(t,{name:n})=>({id:t.name,cells:[a`<div class="mono">${t.name}</div>${t.description?a`<div class="meta">${t.description}</div>`:d}`,Ae(n(t.infoObject)),Zn(t.type,t.represents),Zn(t.inputType,t.processing),Ae(t.defaults.join(", "))]});function Xn(t,n){let{block:e,name:r}=n,i=(s,o,l,c,m)=>m.length?e(s,o,a`<erpl-divided-table
          .header=${l}
          .columns=${c}
          .rows=${m}
        ></erpl-divided-table>`):d;return[e("query","Query",a`<erpl-kv-table
      .entries=${t.infoProvider?[{label:"Provider",value:r(t.infoProvider),mono:!0}]:[]}
    ></erpl-kv-table>`),i("axes","Rows, columns, free characteristics",["Axis","Characteristic","Description"],[1,3,4],t.characteristics.map(s=>({id:`${s.axis}/${s.name}`,cells:[Fi[s.axis],Ae(s.structure?s.name:r(s.name)),s.title]}))),i("filters","Filters and default values",["Characteristic","Selection","Kind"],[2,5,1],t.filters.map((s,o)=>({id:`${o}/${s.name}`,cells:[Ae(r(s.name)),Ae(s.condition),s.kind]}))),i("variables","Variables",["Variable","InfoObject","Type","Entry","Default"],[6,5,5,5,3],t.variables.map(s=>Vi(s,n))),i("keyfigures","Key figures",["Key figure","Kind","Definition"],[6,3,10],t.keyFigures.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.name,s.kind,Ae(s.exception&&!s.definition?.includes("[exception")?`${s.definition??""} [exception: ${s.exception}]`:s.definition)]}))),i("conditions","Conditions",["Condition","Rule"],[3,5],t.conditions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.active?s.name:`${s.name} (inactive)`,Ae(s.rules.join("; "))]}))),i("exceptions","Exceptions",["Exception","Key figure","Alert levels"],[3,3,5],t.exceptions.map((s,o)=>({id:`${o}/${s.name}`,cells:[s.active?s.name:`${s.name} (inactive)`,s.keyFigures.join(", "),s.levels.map(Hi)]})))]}var Ji=new Set(["hcpr_input","lineage","field_mapping","xref","elem-provider"]);function er(t){return Ji.has(t.kind)||t.kind==="uses"&&t.fromObjectType!=="FUGR/FF"}function Et(t,n,e){let r=t==="depends-on";return[...n.filter(i=>er(i)!==r).map(i=>({edge:i,side:"to"})),...e.filter(i=>er(i)===r).map(i=>({edge:i,side:"from"}))]}async function qe(t){let n=await t(),e=[...n.edges];for(;n.nextCursor!==null;)n=await t(n.nextCursor),e.push(...n.edges);return e}var Ot=()=>({refs:new Map,inputs:new Map}),tr=500,Ki=new Set(["lineage","xref","elem-provider"]);async function nr(t,n){let e=Ot(),{id:r,bw:i}=n,s=i&&(i.query||i.trfn||i.dtp);if(!i||!(i.infoObject||i.hcpr||s||i.providerFields.length))return e;let o=async()=>{let c=await qe(m=>t.edgesFrom(r,{maxResults:tr,cursor:m}));for(let m of c)m.resolution==="resolved"&&m.toTechnicalName&&e.refs.set(m.toTechnicalName,m.toId)},l=async()=>{let c=await qe(m=>t.edgesTo(r,{maxResults:tr,cursor:m}));for(let m of c)m.fromTechnicalName&&(m.kind==="hcpr_input"?e.inputs.set(m.fromTechnicalName,m.fromId):s&&Ki.has(m.kind)&&e.refs.set(m.fromTechnicalName,m.fromId))};return await Promise.allSettled([o(),i.hcpr||s?l():Promise.resolve()]),e}var Wi=200,Gi=200;function Qi(t){let[n="",e]=t.split("@"),r=n.split(".").join(" › ");return e?`Attribute ${e} of ${r}`:`Element ${r}`}var Yi={NAV:"navigation",DIS:"display"},Y=class extends k{constructor(){super(...arguments);this.references=Ot();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:r}=this;if(this.references=Ot(),!e||!r)return;let i=await nr(r,e);e===this.entity&&r===this.transport&&(this.references=i)}name(e,r=this.references.refs){if(!e)return e;let i=r.get(e);if(!i)return e;let s={name:"entity",id:i};return a`<a href=${j(s)} @click=${o=>L(this,o,s)}>${e}</a>`}block(e,r,i){return a`<section data-block=${e}>
      <erpl-section-label .text=${r}></erpl-section-label>
      ${i}
    </section>`}unread(e){if(e.schemaComplete)return d;let r=Math.max(e.unknownPartsTotal,e.unknownParts.length),i=r?`${r} ${r===1?"part":"parts"} not read`:"Some parts not read",s=r-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${i} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul>${e.unknownParts.map(o=>a`<li>${Qi(o)} <span class="mono meta">${o}</span></li>`)}</ul>
            ${s>0?a`<p class="meta">… and ${s} more</p>`:d}`:d}
    </div>`}missing(e){let r=this.entity?.objectType,i=r==="TRFN"||r==="DTPA";return e.detailsUnavailable===null&&!(i&&!e.trfn&&!e.dtp)?d:this.block("unavailable","Definition",a`<p class="muted" role="note">
      ${e.detailsUnavailable===null?"No definition of this object was read, so its fields and rules are not shown.":`Details not available from this system: ${e.detailsUnavailable}`}
    </p>`)}infoObject(e){let r=e.stockCoverage,i=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),s=(m,f)=>({label:m,value:f&&this.name(f),mono:!0}),o=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:s("Reference characteristic",e.exceptionRefIobj),l=Re([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},o,s("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},s("Inflow",e.inflowIobj),s("Outflow",e.outflowIobj),s("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:r?.periods},{label:"Stock coverage calculation",value:r?.calculationType},s("Stock key figure",r?.stockKeyfigure??null),s("Demand key figure",r?.demandKeyfigure??null),{label:"Time granularity",value:r?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((m,f)=>a`${f?", ":""}${this.name(m)}`):null,mono:!0},{label:"Master data",value:At(e.hasMasterData)},{label:"Texts",value:At(e.hasTexts,i)},{label:"Hierarchies",value:At(e.hasHierarchies,e.hierarchyTimeDependency)}]),c=e.attributes.map(m=>({id:m.name,cells:[a`<span class="mono">${this.name(m.name)}</span>`,[m.type&&(Yi[m.type]??m.type),m.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${m.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${l}></erpl-kv-table>`)}
      ${c.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${c}
          ></erpl-divided-table>`):d}
    `}nodes(e){let r=[...e.nodes];for(let{node:i}of e.inputs)r.some(s=>s.name===i)||r.push({name:i,type:null,isDefault:!1,joins:[]});return r.map(i=>{let s=e.inputs.filter(o=>o.node===i.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(e.mappings.filter(l=>l.node===i.name&&l.input===o.input).length)]}));return this.block(`node-${i.name}`,`${i.type??"node"} ${i.name}`,a`
        ${i.joins.map(o=>a`<p class="join mono">Join: ${Kn(o)}</p>`)}
        ${s.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${s}
            ></erpl-divided-table>`:d}
      `)})}mappings(e){if(!e.mappings.length)return d;let r=this.filter.trim().toLowerCase(),i=r?e.mappings.filter(c=>[c.target,sn(c),c.input,c.node].some(m=>m.toLowerCase().includes(r))):e.mappings,s=new Set(e.mappings.map(c=>c.node)).size>1,o=i.slice(0,Wi).map(c=>({id:`${c.node}/${c.input}/${c.target}`,cells:[a`<span class="mono">${this.name(c.target)}</span>`,a`<span class="mono">← ${sn(c)}</span>`,a`<span class="mono muted">${c.input}</span>`,...s?[a`<span class="mono muted">${c.node}</span>`]:[]]})),l=i.length-o.length;return this.block("mappings","Mappings",a`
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
    `)}transformation(e){let r=Re([{label:"Source",value:Ue(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:Ue(this.name(e.targetName),e.targetType),mono:!0}]),i=e.rules.map((o,l)=>({id:`rule-${l}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${Wn(o,c=>this.name(c))}</span>`]})),s=e.routines.map((o,l)=>({id:`routine-${l}`,cells:[a`<span class="mono">${Gn(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${r}></erpl-kv-table>`)}
      ${i.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${i}
          ></erpl-divided-table>`):d}
      ${s.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${s}></erpl-divided-table>`):d}
    `}providerFields(e){if(!e.providerFields.length||this.viewed(e))return d;let r=e.providerFields.slice(0,Gi).map((s,o)=>({id:`field-${o}`,cells:[a`<span class="mono">${s.name}</span>`,a`<span class="mono">${this.name(s.infoObject)}</span>`,a`<span class="mono">${s.dimension}</span>`,[s.role?.replaceAll("_"," "),s.aggregation].filter(Boolean).join(" · ")]})),i=e.providerFields.length-r.length;return this.block("fields","Provider fields",a`
      <erpl-divided-table .header=${["Field","InfoObject","Dimension","Role"]} .columns=${[2,2,2,2]}
        .rows=${r}></erpl-divided-table>
      ${i>0?a`<p class="meta">${i} more — <span class="mono">erpl-adt catalog get</span> shows all.</p>`:d}
    `)}viewed(e){return!!(e.infoObject||e.adso||e.hcpr||e.trfn||e.query||e.dtp||e.rsds)}other(e){if(this.viewed(e))return d;let r=Object.keys(e.raw).filter(i=>i!=="schema_complete"&&i!=="details_unavailable"&&!i.startsWith("unknown_parts")&&!(i==="provider_fields"&&e.providerFields.length));return r.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${r.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):d}render(){let e=this.entity?.bw;if(!e)return d;let r=e.adso?Re([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[],i={block:(s,o,l)=>this.block(s,o,l),name:s=>this.name(s)};return a`
      ${this.missing(e)}
      ${this.unread(e)}
      ${e.query?Xn(e.query,i):d}
      ${e.dtp?Qn(e.dtp,i):d}
      ${e.rsds?Yn(e.rsds,i):d}
      ${e.infoObject?this.infoObject(e.infoObject):d}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${r}></erpl-kv-table>`):d}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:d}
      ${e.trfn?this.transformation(e.trfn):d}
      ${this.providerFields(e)}
      ${this.other(e)}
    `}};Y.styles=[S,_`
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
    `],p([v({attribute:!1})],Y.prototype,"entity",2),p([P({context:E,subscribe:!0}),v({attribute:!1})],Y.prototype,"transport",2),p([y()],Y.prototype,"references",2),p([y()],Y.prototype,"filter",2),p([y()],Y.prototype,"showUnread",2),Y=p([T("erpl-bw-section")],Y);var N=t=>typeof t=="object"&&t!==null&&!Array.isArray(t),C=t=>N(t)?t:null,$=t=>Array.isArray(t)?t.filter(N):[],b=t=>typeof t=="string"?t:null;function u(t){return typeof t=="string"?t===""?null:t:typeof t=="number"||typeof t=="boolean"?String(t):null}var z=t=>Array.isArray(t)?t.map(u).filter(n=>n!==null):[],R=t=>typeof t=="number"?Math.trunc(t):null,A=t=>typeof t=="boolean"?t:null,Zi=new Set(["aq","id","sap","psa","dtp","ods","odp","sid","abap","hana","bw","ncum","url"]);function at(t){let e=t.replace(/([a-z0-9])([A-Z])/g,"$1 $2").split(/[\s_]+/).filter(Boolean).map(r=>Zi.has(r.toLowerCase())?r.toUpperCase():r.toLowerCase()).join(" ");return e.charAt(0).toUpperCase()+e.slice(1)}var Pt=t=>t==="true"?"Yes":t==="false"?"No":t;var Xi=7;function ir(t,n){let e=Te(t.extractedAt);return[t.domain,t.objectType,t.technicalName,e&&`extracted ${kt(e,n)}`].filter(Boolean).join(" · ")}function sr(t,n){if(t.bw&&(!t.bw.schemaComplete||t.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(t.isCurated)return{kind:"success",label:"Curated"};let e=Te(t.extractedAt),r=i=>Date.UTC(i.getFullYear(),i.getMonth(),i.getDate());return e&&(r(n)-r(e))/864e5>Xi?{kind:"neutral",label:"Stale"}:null}var or=t=>t.filter(n=>!!n.value);function ar(t){return or([{label:"Definition",value:t.bizDefinition,multiline:!0},{label:"Owner",value:t.bizOwner},{label:"Line of business",value:t.bizLob},{label:"Confidentiality",value:t.bizConfidentiality&&St(t.bizConfidentiality)},{label:"Curated by",value:t.bizCuratedBy},{label:"Curated at",value:ne(t.bizCuratedAt)}])}function lr(t){if(!t.dataType)return"";let n=t.notes?.precision,e=t.length??(typeof n=="number"?n:null);return e===null?t.dataType:`${t.dataType}(${t.decimals?`${e},${t.decimals}`:e})`}function es(t){return N(t)?[[t.low,t.high].filter(e=>e!==void 0&&e!=="").join(" – "),t.text].filter(Boolean).join(" "):String(t)}var ts=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function ns(t){return t.annotations?t.annotations.map(String):Object.entries(t.notes??{}).filter(([n,e])=>!ts.has(n)&&!(n==="info_object"&&e===t.name)).map(([n,e])=>`${n}: ${typeof e=="object"?JSON.stringify(e):e}`)}var rr=t=>t.length?a`${t.map(n=>a`<div>${n}</div>`)}`:null;function cr(t){return or([{label:"Check table",value:t.checkTable,mono:!0},{label:"Fixed values",value:rr((t.fixedValues??[]).map(es))},{label:"Aggregation",value:t.aggregation},{label:"Unit",value:t.unit,mono:!0},{label:"Exception aggregation",value:t.exceptionAggregation},{label:"Non-cumulative",value:t.nonCumulative?"Yes":null},{label:"Formula",value:t.formula,mono:!0},{label:"Source expression",value:t.sourceExpression,mono:!0},{label:"Annotations",value:rr(ns(t)),mono:!0}])}var K=class extends k{constructor(){super(...arguments);this.entityId="";this.readOnly=!1;this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let r=this.renderRoot.querySelector(".more");r&&!e.composedPath().includes(r)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let r=await this.transport.getEntity(this.entityId);if(e!==this.request)return;this.entity=r,Se(this,Ct,{id:this.entityId,entity:r}),Se(this,pe,{title:r?r.technicalName:"Not found"})}catch(r){e===this.request&&(this.failure=r instanceof Error?r.message:String(r))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,r){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,H(this,r)}}>${e}</button>`}link(e,r,i=""){return a`<a class=${i} href=${j(e)}
      @click=${s=>L(this,s,e)}>${r}</a>`}renderHeader(e,r){let i=sr(e,r);return a`<header>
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
      <div class="subtitle mono">${ir(e,r)}</div>
    </header>`}renderContext(e){let r=ar(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${r.length?a`<erpl-kv-table .entries=${r}></erpl-kv-table>`:a`<p class="muted">Not curated yet${this.readOnly?d:a` · ${this.link({name:"curate",id:e.id},"Add business context")}`}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return d;let r=e.fields.some(c=>c.role),i=e.fields.some(c=>c.dataType),s=e.fields.some(c=>c.description),o=(...c)=>c.filter(([m])=>m).map(([,m])=>m),l=e.fields.map(c=>{let m=cr(c);return{id:c.name,cells:o([!0,a`<span class="mono">${c.name}</span>${c.isKey?a` <span class="meta">key</span>`:d}`],[r,c.role?.replace(/_/g," ")??""],[i,a`<span class="mono">${lr(c)}</span>`],[s,c.description??""]),detail:m.length?a`<erpl-kv-table .entries=${m}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${Rt(e.id,a`<erpl-divided-table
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
    </div>`}};K.styles=[S,_`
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
    `],p([v({attribute:"entity-id"})],K.prototype,"entityId",2),p([P({context:E,subscribe:!0}),v({attribute:!1})],K.prototype,"transport",2),p([v({attribute:"read-only",type:Boolean})],K.prototype,"readOnly",2),p([v({attribute:!1})],K.prototype,"now",2),p([y()],K.prototype,"entity",2),p([y()],K.prototype,"failure",2),p([y()],K.prototype,"menuOpen",2),K=p([T("erpl-entity-page")],K);var he=class{constructor(n,e){this.host=n;this.panels=e;this.stop=[];n.addController(this)}hostConnected(){let n=()=>this.host.requestUpdate();if(window.addEventListener("resize",n),this.stop=[...this.panels.map(e=>e.subscribe(n)),()=>window.removeEventListener("resize",n)],typeof ResizeObserver<"u"){let e=new ResizeObserver(n);e.observe(this.host),this.stop.push(()=>e.disconnect())}}hostDisconnected(){for(let n of this.stop)n();this.stop=[]}};var pr="http://www.w3.org/2000/svg",dr="http://www.w3.org/1999/xlink",rs=new Set(["svg","g","defs","desc","title","rect","circle","ellipse","line","polyline","polygon","path","text","tspan","marker","linearGradient","radialGradient","stop","clipPath","pattern","mask"]),ur=t=>new Set(t.split(" ")),is=ur("id class role x y x1 y1 x2 y2 dx dy cx cy r rx ry width height viewbox preserveaspectratio d points transform fill fill-opacity fill-rule stroke stroke-width stroke-opacity stroke-dasharray stroke-dashoffset stroke-linecap stroke-linejoin stroke-miterlimit paint-order opacity color visibility display pointer-events font-family font-size font-weight font-style letter-spacing text-anchor dominant-baseline alignment-baseline marker-start marker-mid marker-end markerwidth markerheight markerunits refx refy orient offset stop-color stop-opacity gradientunits gradienttransform patternunits patterncontentunits patterntransform clip-path clip-rule clippathunits mask maskunits maskcontentunits vector-effect style href"),ss=ur("fill fill-opacity stroke stroke-width stroke-opacity stroke-dasharray stroke-linecap stroke-linejoin opacity color font-family font-size font-weight font-style letter-spacing text-anchor dominant-baseline pointer-events stop-color stop-opacity"),os=t=>!t.includes("\\")&&!/image-set|image\s*\(|cross-fade|url\s*\((?!\s*["']?\s*#)/i.test(t),as=t=>t.split(";").filter(n=>ss.has(n.split(":")[0].trim().toLowerCase())).join(";").trim();function ls(t){let n=t.localName.toLowerCase(),e=t.value;return t.name==="xmlns"||/^(xmlns|xml):/.test(t.name)||!is.has(n)&&!/^(data|aria)-/.test(n)||!os(e)?null:n==="href"?e.trim().startsWith("#")?e:null:n==="style"?as(e)||null:e}function mr(t){let n=document.createElementNS(pr,t.localName);for(let e of t.attributes){let r=ls(e);r!==null&&(e.namespaceURI===dr?n.setAttributeNS(dr,e.name,r):e.name.includes(":")||n.setAttribute(e.name,r))}for(let e of t.childNodes)e.nodeType===Node.TEXT_NODE?n.append(e.textContent??""):e.nodeType===Node.ELEMENT_NODE&&hr(e)&&n.append(mr(e));return n}var hr=t=>(t.namespaceURI===pr||t.namespaceURI===null)&&rs.has(t.localName);function gr(t){let n=new DOMParser().parseFromString(t,"image/svg+xml"),e=n.documentElement;return!e||e.localName!=="svg"||!hr(e)||n.getElementsByTagName("parsererror").length?null:mr(e)}var cs="erpl-graph-state",fr="(prefers-color-scheme: dark)",ds=.6,ps=1.25,Mt=1.25,us=240,ms=16;function hs({upstream:t,downstream:n}){return!t&&!n?"Not everything is shown: the lineage goes on beyond this graph.":`Not everything is shown: ${[t&&`${t} upstream`,n&&`${n} downstream`].filter(Boolean).join(" and ")} objects are left out.`}function gs(){let t=document.documentElement.dataset.theme;return t==="light"||t==="dark"?t:window.matchMedia?.(fr).matches?"dark":"light"}var F=class extends k{constructor(){super();this.entityId="";this.direction="both";this.depth=3;this.thumbnail=!1;this.resizable=!1;this.unavailable="";this.zoom=null;this.natural=0;this.naturalHeight=0;this.centred="";this.tall=0;this.height=new re({name:"height.lineage",min:200,max:()=>window.innerHeight*3});this.request=0;this.onScheme=()=>void this.load();new he(this,[this.height])}connectedCallback(){super.connectedCallback(),this.scheme=window.matchMedia?.(fr),this.scheme?.addEventListener("change",this.onScheme)}disconnectedCallback(){this.scheme?.removeEventListener("change",this.onScheme),this.resize?.disconnect(),this.resize=void 0,super.disconnectedCallback()}willUpdate(e){["entityId","direction","depth","transport"].some(r=>e.has(r))&&(this.picture=void 0,this.unavailable="",this.zoom=null,this.load())}updated(){let e=this.resizable?this.height.size:void 0;this.toggleAttribute("data-sized",e!==void 0),e!==void 0&&this.style.setProperty("--graph-height",`${e}px`),this.size(),this.resizable&&(this.tall=this.renderRoot.querySelector(".canvas")?.offsetHeight??0);let r=this.unavailable?"none":this.picture?this.picture.diagram.edges.length?"ready":"empty":"loading";this.dataset.state!==r&&(this.dataset.state=r,this.dispatchEvent(new CustomEvent(cs,{detail:r})))}size(){let e=this.renderRoot.querySelector(".canvas"),r=this.picture?.svg;if(!e||!r||this.thumbnail||!this.natural)return;if(!this.resize&&typeof ResizeObserver<"u"){this.resize=new ResizeObserver(()=>this.zoom===null&&this.size()),this.resize.observe(this);let l=this.getRootNode().host;l&&this.resize.observe(l)}this.fitFrame(e);let i=e.clientWidth,s=this.scale(e);r.style.width=`${Math.round(this.natural*s)}px`;let o=this.zoom===null?`${i}x${this.highest(e)}`:this.centred;i&&(this.shown!==this.picture||this.centred!==o)&&(this.shown=this.picture,this.centred=o,this.centre(e))}fitFrame(e){let r=getComputedStyle(this),i=Number.parseFloat(r.getPropertyValue("--erpl-frame-height"));if(!i){e.style.maxHeight="";return}let s=Number.parseFloat(r.getPropertyValue("--erpl-graph-max-height"))||1/0,o=i-e.getBoundingClientRect().top-ms;e.style.maxHeight=`${Math.round(Math.max(us,Math.min(s,o)))}px`}highest(e){return(this.resizable?this.height.size:void 0)??(Number.parseFloat(getComputedStyle(e).maxHeight)||0)}scale(e){if(this.zoom!==null)return this.zoom;let r=e?.clientWidth??0;if(!r)return 1;let i=this.highest(e),s=this.resizable?window.innerHeight-e.getBoundingClientRect().top:0;s>this.height.min&&(i=Math.min(i||s,s));let o=i&&this.naturalHeight?i/this.naturalHeight:1/0;return Math.min(ps,Math.max(ds,Math.min(r/this.natural,o)))}centre(e){let r=e.querySelector("rect.current");if(!r)return;let i=r.getBoundingClientRect(),s=e.getBoundingClientRect();i.left>=s.left&&i.right<=s.right&&i.top>=s.top&&i.bottom<=s.bottom||(e.scrollLeft+=i.left+i.width/2-(s.left+s.width/2),e.scrollTop+=i.top+i.height/2-(s.top+s.height/2))}zoomBy(e){let r=this.renderRoot.querySelector(".canvas"),i=this.scale(r)*e;this.zoom=Math.min(4,Math.max(.2,Math.round(i*100)/100))}fit(){this.zoom=null,this.centred=""}async load(){let e=++this.request,{transport:r,entityId:i,direction:s,depth:o}=this;if(!(!r||!i))try{let l=await r.lineageDiagram(i,{direction:s,maxDepth:o,variant:gs()});if(e!==this.request)return;let c=l.renderer!=="none"&&l.svg?gr(l.svg):null;if(!c){this.picture=void 0,this.unavailable=l.reason??"the server sent no picture";return}this.unavailable="",this.picture={diagram:l,svg:this.prepare(c,l)}}catch(l){if(e!==this.request)return;this.picture=void 0,this.unavailable=l instanceof Error?l.message:String(l)}}prepare(e,r){this.natural=Number.parseFloat(e.getAttribute("width")??"")||0,this.naturalHeight=Number.parseFloat(e.getAttribute("height")??"")||0,e.removeAttribute("height"),e.setAttribute("width","100%"),e.setAttribute("role","group"),e.setAttribute("aria-label",e.getAttribute("data-summary")??"Lineage diagram");let i=new Map(r.nodes.map(s=>[s.id,s]));for(let s of e.querySelectorAll("rect[data-node]")){let o=i.get(s.getAttribute("data-node"));if(!o||(o.id===this.entityId&&(s.classList.add("current"),s.setAttribute("aria-current","true")),this.thumbnail))continue;s.setAttribute("tabindex","0"),s.setAttribute("role","link");let l=o.displayName===o.technicalName?"":o.displayName;s.setAttribute("aria-label",[o.technicalName,o.subtype||o.objectType,l].filter(Boolean).join(", "))}return e}open(e){let i=e.target.closest("rect[data-node]")?.getAttribute("data-node");this.thumbnail||!i||!this.picture?.diagram.nodes.some(s=>s.id===i)||(e.preventDefault(),H(this,{name:"entity",id:i}))}onKey(e){e.key==="Enter"||e.key===" "?this.open(e):e.key==="+"||e.key==="="?this.zoomBy(Mt):e.key==="-"?this.zoomBy(1/Mt):e.key==="0"&&this.fit()}render(){if(this.unavailable)return this.thumbnail?d:a`<p class="meta note">No graph: ${this.unavailable}</p><slot name="fallback"></slot>`;let e=this.picture;if(!e)return this.transport&&this.entityId?a`<p class="meta">Loading…</p>`:d;let{diagram:r,svg:i}=e;if(this.thumbnail){let s={name:"relate",id:this.entityId,lens:"lineage",view:"graph"};return a`<a href=${j(s)} aria-label="Open the lineage graph"
        @click=${o=>L(this,o,s)}><div class="canvas">${i}</div>
        ${r.truncated?a`<span class="meta">Cut off: open the full graph</span>`:d}</a>`}return a`<div class="tools" role="group" aria-label="Zoom">
        <button type="button" aria-label="Zoom out" title="Zoom out (-)" @click=${()=>this.zoomBy(1/Mt)}>−</button>
        <button type="button" aria-label="Zoom in" title="Zoom in (+)" @click=${()=>this.zoomBy(Mt)}>+</button>
        <button type="button" aria-label="Fit to view" title="Fit to view (0)" @click=${()=>this.fit()}>Fit</button>
      </div>
      <div class="canvas" tabindex="0" aria-label="Lineage graph; plus, minus and 0 zoom"
        @click=${this.open} @keydown=${this.onKey}>${i}</div>
      ${this.resizable?a`<erpl-splitter pane="above" label="Resize lineage graph height" .panel=${this.height}
            .now=${this.tall} .limit=${this.height.max}></erpl-splitter>`:d}
      ${r.edges.length?d:a`<p class="meta note">No data flow is recorded for this entity.</p>`}
      ${r.truncated?a`<p class="meta note">${hs(r.omitted)}</p>`:d}`}};F.styles=[S,_`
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
    `],p([v({attribute:"entity-id"})],F.prototype,"entityId",2),p([v()],F.prototype,"direction",2),p([v({type:Number})],F.prototype,"depth",2),p([v({type:Boolean,reflect:!0})],F.prototype,"thumbnail",2),p([v({type:Boolean,reflect:!0})],F.prototype,"resizable",2),p([P({context:E,subscribe:!0}),v({attribute:!1})],F.prototype,"transport",2),p([y()],F.prototype,"picture",2),p([y()],F.prototype,"unavailable",2),p([y()],F.prototype,"zoom",2),p([y()],F.prototype,"tall",2),F=p([T("erpl-lineage-graph")],F);var ge=(t,n)=>t<n?-1:t>n?1:0;var Ee=new Set(["ELEM","IOBJ"]),an=[{code:"ADSO",meaning:"DataStore object (advanced): a BW table that stores data."},{code:"HCPR",meaning:"CompositeProvider: a view that unions or joins other providers."},{code:"MPRO",meaning:"MultiProvider: the older form of a CompositeProvider."},{code:"CUBE",meaning:"InfoCube: an older, star-schema data store."},{code:"IOBJ",meaning:"InfoObject: a characteristic or key figure that fields are built from."},{code:"IOBJ CHA",meaning:"Characteristic: what data is broken down by, e.g. customer."},{code:"IOBJ KYF",meaning:"Key figure: what is measured, e.g. revenue."},{code:"ELEM",meaning:"Query element: a query or one of its reusable parts."},{code:"REP",meaning:"Query (report) on a provider."},{code:"RKF",meaning:"Restricted key figure: a key figure limited to some values."},{code:"CKF",meaning:"Calculated key figure: a key figure computed by a formula."},{code:"RSDS",meaning:"DataSource: data as it arrives from a source system."},{code:"TRFN",meaning:"Transformation: the field mapping and rules of a load."},{code:"DTPA",meaning:"Data transfer process: the job that moves data from a source to a target."}];function He(t,n){return t==="ELEM"&&n?n:t==="IOBJ"&&n?`IOBJ ${n}`:t}var br=t=>an.find(n=>n.code===t)?.meaning??"";function fs(t){let n=t.replace(/^(DTP|TR)_/,"");return n.length>=24&&/^[0-9A-Z]+$/.test(n)&&/\d/.test(n)}function Ve(t,n){let e=!!n&&n!==t;return e&&fs(t)?{title:n,detail:t,mono:!1}:{title:t,detail:e?n:"",mono:!0}}var bs=500,on=new WeakMap;function vr(t,n){let e=on.get(t);if(!e){on.set(t,e=new Map);let i=t.onInvalidate?.(()=>(on.delete(t),i?.()))}let r=e.get(n);return r||(r=(async()=>{let i=new Map,s;do{let o=await t.search("",{objectType:n,maxResults:bs,cursor:s});for(let{entity:l}of o.hits)l.objectSubtype&&i.set(l.id,l.objectSubtype);s=o.hasMore?o.nextCursor??void 0:void 0}while(s!==void 0);return i})().catch(()=>(e.delete(n),new Map)),e.set(n,r)),r}function vs(t,n){return n==="from"?{id:t.fromId,name:t.fromTechnicalName,title:t.fromDisplayName,objectType:t.fromObjectType??"",subtype:t.fromSubtype}:{id:t.toId,name:t.toTechnicalName,title:t.toDisplayName,objectType:t.toObjectType??"",subtype:t.toSubtype}}function Pe(t){let n=new Map;for(let{edge:e,side:r}of t){let i=vs(e,r),s=e.resolution==="resolved"?"":e.resolution,o=s!==""||i.name===null,l=n.get(i.id);l?(l.kinds=[...new Set([...l.kinds,...e.kinds])],o||Object.assign(l,{unsure:o,resolution:s})):n.set(i.id,{...i,kinds:[...new Set(e.kinds)],unsure:o,resolution:s,edge:e,side:r})}return[...n.values()]}var Oe=(t,n)=>He(t.objectType,t.subtype??n.get(t.id)),jt=t=>[...new Set(t.kinds.map(Bn))].join(", "),ln=t=>t.resolution?`${jt(t)} · ${t.resolution}`:jt(t),fe=t=>t.name===null?t.id:Ve(t.name,t.title).title;function lt(t,n){return[...t].sort((e,r)=>ge(Oe(e,n),Oe(r,n))||ge(fe(e),fe(r)))}function Dt(t,n,e){let r=[fe(t),t.name,t.title,Oe(t,n),ln(t)].join(" ").toLowerCase();return e.toLowerCase().split(/\s+/).every(i=>r.includes(i))}async function Nt(t,n){let e=[...Ee].filter(i=>n.some(s=>s.objectType===i&&!s.subtype&&s.name!==null)),r=await Promise.all(e.map(i=>vr(t,i)));return new Map(r.flatMap(i=>[...i]))}var Je=class extends k{constructor(){super(...arguments);this.code=""}updated(){this.title=br(this.code)}render(){return a`${this.code}`}};Je.styles=[S,_`
      :host { display: inline-block; flex: none; padding: 0 5px; border: 1px solid var(--line-strong);
        border-radius: var(--radius-xs); font-size: 10px; font-weight: 600; line-height: 1.6;
        letter-spacing: 0.02em; color: var(--ink-muted); white-space: nowrap; vertical-align: 1px; }
      :host([code='']) { display: none; }
    `],p([v()],Je.prototype,"code",2),Je=p([T("erpl-type-badge")],Je);function yr(t){return[{label:"System",value:b(t.system_sid)},{label:t.domain==="BW"?"InfoArea":"Package",value:b(t.package_or_infoarea)},{label:"Changed by",value:b(t.changed_by)},{label:"Changed at",value:ne(b(t.changed_at))},{label:"Extracted",value:ne(b(t.extracted_at))}].filter(n=>!!n.value)}function xr(t,n){return lt(t,n).map(e=>wr(e,jt(e),n))}function wr(t,n,e){let r=t.name===null?"Not in the catalog":Ve(t.name,t.title).detail||void 0;return{id:t.name===null?null:t.id,name:fe(t),what:n,code:Oe(t,e),title:r,unsure:t.name===null}}function $r(t,n){let e=new Map,r=new Map;for(let i of t){let s=i.depth??1;i.toId!==n&&(!r.has(i.toId)||s<e.get(i.toId))&&(r.set(i.toId,i),e.set(i.toId,s))}return{rows:Pe([...r.values()].map(i=>({edge:i,side:"to"}))),hops:e}}function kr({rows:t,hops:n},e){return lt(t,e).map(r=>{let i=n.get(r.id);return wr(r,`${i} ${i===1?"hop":"hops"}`,e)})}var _r=500,Cr=3,ys=2,Tr=20,xs=8,U=class extends k{constructor(){super(...arguments);this.entityId="";this.noLineage=!1;this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.pictured=!1;this.subtypes=new Map;this.filters={};this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1,this.pictured=!1,this.filters={},this.subtypes=new Map;let{transport:r,entityId:i}=this;if(!r||!i)return;let s=async(m,f)=>{try{let g=await f();e===this.request&&(this.loaded={...this.loaded,[m]:g})}catch(g){let h=me(g);e===this.request&&(this.failures={...this.failures,[m]:h})}};s("provenance",async()=>yr(await r.callTool("catalog_get",{id:i,sections:["all"]})));let o=Promise.all([qe(m=>r.edgesFrom(i,{maxResults:_r,cursor:m})),qe(m=>r.edgesTo(i,{maxResults:_r,cursor:m}))]),l=async m=>{let f=await Nt(r,m);e===this.request&&f.size&&(this.subtypes=new Map([...this.subtypes,...f]))},c=async m=>{let f=Pe(Et(m,...await o));return l(f),f};s("depends-on",()=>c("depends-on")),s("used-by",()=>c("used-by")),s("downstream",async()=>{let m=await r.lineage(i,{maxDepth:Cr});e===this.request&&(this.truncated=m.truncated);let f=$r(m.chain,i);return l(f.rows),f}),s("drivers",async()=>(await r.driverTree(i)).filter(m=>m.formula).map(m=>({id:null,name:m.name,what:m.formula,mono:!0})))}renderRow(e){let r=e.id===null?null:{name:"entity",id:e.id},i=r?a`<a class="name mono" href=${j(r)}
          @click=${s=>L(this,s,r)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"} ${e.unsure?"unsure":""}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line"><span class="who">${i} ${e.code?a`<erpl-type-badge code=${e.code}></erpl-type-badge>`:d}</span><span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:d}
    </li>`}renderList(e,r){if(!r.length)return a`<p class="muted">None</p>`;let i=this.expanded.has(e)||r.length<=Tr;return a`<ul>${(i?r:r.slice(0,Tr)).map(s=>this.renderRow(s))}</ul>
      ${i?d:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${r.length}</button>`}`}renderRelated(e,r,i,s){let o=this.filters[e]??"",l=o?i.filter(c=>Dt(c,this.subtypes,o)):i;return a`${i.length>xs?a`<input type="search" aria-label="Filter ${r}" placeholder="Filter ${i.length} by name or type"
            .value=${o} @input=${c=>this.filters={...this.filters,[e]:c.target.value}} />`:d}
      ${i.length&&!l.length?a`<p class="muted">No match</p>`:this.renderList(e,s(l))}`}renderSection(e,r,i,s){let o=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${r}></erpl-section-label>
      ${o!==void 0?a`<p class="error" role="alert">Could not load: ${o}</p>`:i===void 0?a`<p class="muted">Loading…</p>`:s(i)}
    </section>`}renderEdges(e,r){return this.renderSection(e,r,this.loaded[e],i=>this.renderRelated(e,r,i,s=>xr(s,this.subtypes)))}renderDownstream(){let e=this.loaded["used-by"]?.length??0;return this.renderSection("downstream","Downstream",this.loaded.downstream,r=>a`${this.renderRelated("downstream","Downstream",r.rows,i=>kr({rows:i,hops:r.hops},this.subtypes))}
      ${this.truncated?a`<p class="meta">The data flow continues beyond ${Cr} hops.</p>`:d}
      ${!r.rows.length&&e?a`<p class="meta pointer">No data flows on from here; see Used by (${e}) above.</p>`:d}`)}render(){if(!this.entityId||!this.transport)return d;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,r=>a`<erpl-kv-table .entries=${r}></erpl-kv-table>`)}
      ${this.noLineage?d:a`<section data-section="lineage" ?hidden=${!this.pictured}>
            ${this.pictured?a`<erpl-section-label text="Lineage"></erpl-section-label>`:d}
            <erpl-lineage-graph thumbnail entity-id=${this.entityId} direction="both" depth=${ys}
              .transport=${this.transport}
              @erpl-graph-state=${r=>this.pictured=r.detail==="ready"}
            ></erpl-lineage-graph>
          </section>`}
      ${this.renderEdges("depends-on","Depends on")} ${this.renderEdges("used-by","Used by")}
      ${this.renderDownstream()}
      ${e?this.renderSection("drivers","Drivers",this.loaded.drivers,r=>this.renderList("drivers",r)):d}`}};U.styles=[S,_`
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
    `],p([v({attribute:"entity-id"})],U.prototype,"entityId",2),p([v({type:Boolean,attribute:"no-lineage"})],U.prototype,"noLineage",2),p([P({context:E,subscribe:!0}),v({attribute:!1})],U.prototype,"transport",2),p([y()],U.prototype,"loaded",2),p([y()],U.prototype,"failures",2),p([y()],U.prototype,"expanded",2),p([y()],U.prototype,"truncated",2),p([y()],U.prototype,"pictured",2),p([y()],U.prototype,"subtypes",2),p([y()],U.prototype,"filters",2),U=p([T("erpl-entity-rail")],U);var Sr={infoarea:["InfoArea","InfoAreas"],package:["Package","Packages"]};function be(t){if(!t)return"";let n=new Map;for(let e of t.split(",")){let[r,i]=e.split(/:(.*)/s);if(!i||!Sr[r])return t;n.set(r,[...n.get(r)??[],i])}return[...n].map(([e,r])=>`${Sr[e][r.length>1?1:0]} ${r.join(", ")}`).join(" · ")}var ws=100,$s=50,ks=150,_s=30,Rr=new WeakMap,M=class extends k{constructor(){super(...arguments);this.selectedId="";this.domain="";this.query="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.only=null;this.chips=[];this.scope="";this.error="";this.searches=0;this.revealed=""}willUpdate(e){if(e.has("transport")){let r=this.transport&&Rr.get(this.transport);this.types=void 0,this.listings=r?.listings??new Map,this.toggled=r?.toggled??new Set,this.text=r?.text??"",this.only=r?.only??null,this.hits=null,this.chips=[],this.revealed="",this.watch(),this.loadTree(),r&&r.revision!==this.transport?.revision&&this.reread()}e.has("query")&&this.query&&(this.text=this.query.trim()),(e.has("transport")||e.has("domain")||e.has("query"))&&this.text&&this.runSearch()}updated(){if(this.transport){let{text:r,only:i,toggled:s,listings:o}=this;Rr.set(this.transport,{text:r,only:i,toggled:s,listings:o,revision:this.transport.revision})}let{reveal:e}=this;e&&e.id===this.selectedId&&this.revealed!==e.id&&this.types&&!this.text&&(this.revealed=e.id,this.open(e))}async open({id:e,domain:r,objectType:i,objectSubtype:s}){let o=`${r}/${i}`,l=s?`${o}/${s}`:o,c={domain:r,objectType:i,...s&&{objectSubtype:s}},m=new Set(this.toggled).add(o).add(l);m.delete(r),this.toggled=m;for(let f=0;f<_s;f++){let g=this.listings.get(l);if(g?.entities.some(h=>h.id===e)||g?.nextCursor===null||(await this.loadRows(l,c),this.listings.get(l)===g))break}await this.updateComplete,this.renderRoot.querySelector('[aria-current="page"]')?.scrollIntoView?.({block:"nearest"})}watch(){this.unwatch?.(),this.unwatch=this.transport?.onInvalidate?.(()=>{this.loadTree(),this.reread(),this.text&&this.runSearch()})}async reread(){let e=[...this.listings];this.listings=new Map,await Promise.all(e.map(([r,i])=>this.loadRows(r,i.options)))}connectedCallback(){super.connectedCallback(),this.hasUpdated&&this.watch()}disconnectedCallback(){super.disconnectedCallback(),this.unwatch?.(),clearTimeout(this.timer),this.timer=void 0}async attempt(e,r=()=>!0){this.error="";try{await e()}catch(i){r()&&(this.error=i instanceof Error?i.message:String(i))}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[r,i]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=r,this.subtypes=i)})}loadRows(e,r){let i=this.transport;if(i)return this.attempt(async()=>{let s=this.listings.get(e),o=await i.search("",{...r,maxResults:ws,cursor:s?.nextCursor??void 0});i!==this.transport||this.listings.get(e)!==s||(this.listings=new Map(this.listings).set(e,{entities:[...s?.entities??[],...o.hits.map(l=>l.entity)],nextCursor:o.hasMore?o.nextCursor:null,options:r}))},()=>i===this.transport)}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let r=++this.searches,i=this.transport,s=this.text,o=e?this.hits:null;if(!s||!i){this.hits=null,this.only=null,this.chips=[],this.error="";return}e||this.loadChips(r,i,s),await this.attempt(async()=>{let l=await i.search(s,{domain:this.domain||void 0,objectType:this.only?.objectType,objectSubtype:this.only?.objectSubtype,maxResults:$s,cursor:o?.nextCursor??void 0});r===this.searches&&(!l.hits.length&&!o&&this.loadScope(i),this.hits={similar:l.hits.length>0&&l.hits.every(c=>c.similar)&&(o?.similar??!0),entities:[...o?.entities??[],...l.hits.map(c=>c.entity)],nextCursor:l.hasMore?l.nextCursor:null,run:r})},()=>r===this.searches)}async loadChips(e,r,i){try{let[s,o]=await Promise.all([r.objectTypes(i),r.objectSubtypes(i)]);if(e!==this.searches)return;let l=f=>f.filter(g=>!this.domain||g.domain===this.domain),c=new Map,m=(f,g,h)=>{let x=He(f,h),w=c.get(x)??{objectType:f,objectSubtype:h,count:0};c.set(x,{...w,count:w.count+g})};for(let f of l(s)){let g=o.filter(h=>h.domain===f.domain&&h.objectType===f.objectType);(!Ee.has(f.objectType)||f.count>g.reduce((h,x)=>h+x.count,0))&&m(f.objectType,f.count)}for(let f of l(o))Ee.has(f.objectType)&&m(f.objectType,f.count,f.objectSubtype);this.chips=[...c.values()].sort((f,g)=>+!Ee.has(f.objectType)-+!Ee.has(g.objectType))}catch{e===this.searches&&(this.chips=[])}}async loadScope(e){try{this.scope=be((await e.stats()).cacheSyncedScope)}catch{this.scope=""}}narrow(e){this.only=e,this.runSearch()}onInput(){this.text=this.input.value.trim(),this.only=null,clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),ks)}toggle(e,r){let i=new Set(this.toggled);i.delete(e)||i.add(e),this.toggled=i,r&&i.has(e)&&!this.listings.has(e)&&r()}onKeyDown(e){let r=[...this.renderRoot.querySelectorAll("[data-item]")],i=e.composedPath()[0],s=r.indexOf(i),{key:o}=e;if(o==="ArrowDown")r[Math.min(s+1,r.length-1)]?.focus();else if(o==="ArrowUp"&&s>=0)(r[s-1]??this.input).focus();else if(o==="Enter"&&i===this.input)this.timer!==void 0?this.runSearch():this.hits?.run===this.searches&&this.hits.entities[0]&&H(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&i.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&i.getAttribute("aria-expanded")==="true")i.click();else return;e.preventDefault()}renderRow(e,r,i=!1){let s={name:"entity",id:e.id},{title:o,detail:l,mono:c}=Ve(e.technicalName,e.displayName);return a`<a
      class="item row level-${r}"
      data-item
      href=${j(s)}
      aria-current=${e.id===this.selectedId?"page":d}
      @click=${m=>L(this,m,s)}
    >
      <span class="line">
        <span class="label ${c?"mono":""}">${o}</span>
        ${i?a`<erpl-type-badge code=${He(e.objectType,e.objectSubtype)}></erpl-type-badge>`:d}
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
    ${o.nextCursor!==null?this.renderMore(i,()=>this.loadRows(e,r)):d}`}renderType({domain:e,objectType:r,count:i}){let s=`${e}/${r}`,o=this.toggled.has(s),l={domain:e,objectType:r},c=this.subtypes.filter(g=>g.domain===e&&g.objectType===r),m=i>c.reduce((g,h)=>g+h.count,0),f=m?()=>this.loadRows(s,l):void 0;return a`${this.renderNode(s,r,i,1,o,f)}
    ${o?a`${c.map(g=>{let h=`${s}/${g.objectSubtype}`,x={...l,objectSubtype:g.objectSubtype},w=this.toggled.has(h);return a`${this.renderNode(h,g.objectSubtype,g.count,2,w,()=>this.loadRows(h,x))}
          ${w?this.renderListing(h,x,3):d}`})}
        ${m?this.renderListing(s,l,2,g=>!g.objectSubtype):d}`:d}`}renderTree(){if(!this.types)return d;let e=this.types.filter(r=>!this.domain||r.domain===this.domain);return e.length?[...new Set(e.map(r=>r.domain))].map(r=>{let i=e.filter(l=>l.domain===r),s=!this.toggled.has(r),o=i.reduce((l,c)=>l+c.count,0);return a`${this.renderNode(r,r,o,0,s)}
      ${s?i.map(l=>this.renderType(l)):d}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderChips(){if(this.chips.length<2&&!this.only)return d;let e=(r,i)=>r?.objectType===i.objectType&&r?.objectSubtype===i.objectSubtype;return a`<div class="chips" role="group" aria-label="Narrow to a type">
      <button type="button" aria-pressed=${String(!this.only)} @click=${()=>this.narrow(null)}>All</button>
      ${this.chips.map(r=>a`<button type="button" aria-pressed=${String(e(this.only,r))}
          @click=${()=>this.narrow(r)}>${He(r.objectType,r.objectSubtype)} ${r.count}</button>`)}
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
            <a href=${j({name:"discover"})} @click=${e=>L(this,e,{name:"discover"})}>All domains</a>
          </div>`:d}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};M.styles=[S,_`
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
    `],p([v({attribute:"selected-id"})],M.prototype,"selectedId",2),p([v()],M.prototype,"domain",2),p([v()],M.prototype,"query",2),p([v({attribute:!1})],M.prototype,"reveal",2),p([P({context:E,subscribe:!0}),v({attribute:!1})],M.prototype,"transport",2),p([y()],M.prototype,"types",2),p([y()],M.prototype,"subtypes",2),p([y()],M.prototype,"toggled",2),p([y()],M.prototype,"listings",2),p([y()],M.prototype,"text",2),p([y()],M.prototype,"hits",2),p([y()],M.prototype,"only",2),p([y()],M.prototype,"chips",2),p([y()],M.prototype,"scope",2),p([y()],M.prototype,"error",2),p([Nn("input")],M.prototype,"input",2),M=p([T("erpl-catalog-explorer")],M);var Me=class extends k{willUpdate(n){n.has("transport")&&this.load()}async load(){this.stats=void 0;try{this.stats=await this.transport?.stats()}catch{}}render(){let n=this.stats,e=be(n?.cacheSyncedScope);return a`
      <p class="muted">Select an object to see its details.</p>
      <p>This catalog is a local, read-only copy of the metadata of your SAP system: what each object is,
        where its data comes from, what uses it, and the business context added here.</p>
      ${n?a`<p class="muted">${n.entityCount} objects${n.systemSid?` from ${n.systemSid}`:""}${e?` · synced: ${e}`:d}</p>`:d}
      <erpl-section-label text="Glossary"></erpl-section-label>
      <dl>
        ${an.map(r=>a`<dt><erpl-type-badge code=${r.code}></erpl-type-badge></dt><dd>${r.meaning}</dd>`)}
      </dl>`}};Me.styles=[S,_`
      :host { max-width: 640px; padding: var(--space-page-padding); }
      p { margin-bottom: var(--space-sm); }
      erpl-section-label { margin: var(--space-lg) 0 var(--space-xs); }
      dl { display: grid; grid-template-columns: 80px minmax(0, 1fr); gap: var(--space-xs) var(--space-sm); margin: 0; }
      dd { margin: 0; color: var(--ink-muted); }
    `],p([P({context:E,subscribe:!0}),v({attribute:!1})],Me.prototype,"transport",2),p([y()],Me.prototype,"stats",2),Me=p([T("erpl-catalog-start")],Me);var Cs=320,Ts=1100,Z=class extends k{constructor(){super();this.selectedId="";this.domain="";this.browsing=!1;this.explorer=new re({name:"width.explorer",initial:276,min:200,max:()=>Math.min(560,this.room-(window.innerWidth>=Ts?this.rail.min:0))});this.rail=new re({name:"width.rail",initial:300,min:220,max:()=>Math.min(window.innerWidth*.6,this.room-(this.explorer.collapsed?0:this.explorer.size))});new he(this,[this.explorer,this.rail]),this.addEventListener(Ct,e=>this.shown=e.detail)}get room(){return(this.clientWidth||window.innerWidth)-Cs-2}willUpdate(e){e.has("selectedId")&&(this.browsing=!1)}updated(){this.style.setProperty("--explorer-width",`${this.explorer.collapsed?0:this.explorer.size}px`),this.style.setProperty("--rail-width",`${this.rail.collapsed?0:this.rail.size}px`),this.toggleAttribute("data-explorer-collapsed",this.explorer.collapsed),this.toggleAttribute("data-rail-collapsed",this.rail.collapsed)}renderMissing(){let e={name:"discover"};return a`<a href=${j(e)} @click=${r=>L(this,r,e)}>Back to Discover</a>`}render(){let e=this.shown?.id===this.selectedId?this.shown.entity:void 0,r=e===null;return a`${this.selectedId?a`<button type="button" class="browse" aria-expanded=${String(this.browsing)}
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
          </div>`:a`<erpl-catalog-start class="home detail alone" .transport=${this.transport}></erpl-catalog-start>`}`}};Z.styles=[S,_`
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
      }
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
    `],p([v({attribute:"selected-id",reflect:!0})],Z.prototype,"selectedId",2),p([v()],Z.prototype,"domain",2),p([P({context:E,subscribe:!0}),v({attribute:!1})],Z.prototype,"transport",2),p([y()],Z.prototype,"shown",2),p([y()],Z.prototype,"browsing",2),Z=p([T("erpl-discover")],Z);var Or=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"csv",title:"CSV",badge:"table",text:"One row per object, for a spreadsheet."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],Ar=(t,n)=>t.includes(n)?t:[...t,n].sort(ge);function Pr(t,n,e=[]){let r=new Map,i={key:"all",name:"Whole catalog",kind:"all",sid:"",sids:[],domains:[],count:0,members:0},s=(l,c,m,f)=>{l.domains=Ar(l.domains,c),m&&(l.sids=Ar(l.sids,m)),l.sid=l.sids.length===1?l.sids[0]:"",l.count+=f,l.members+=f};for(let l of t){let c=b(l.domain)??"",m=b(l.system_sid)??"",f=typeof l.count=="number"?l.count:1;s(i,c,m,f);let g=b(l.package_or_infoarea);if(!g)continue;let h=c==="BW"?"infoarea":"package",x=`${h} ${n?m:""} ${g}`,w=r.get(x);w||r.set(x,w={key:x,name:g,kind:h,sid:"",sids:[],domains:[],count:0,members:0}),s(w,c,m,f)}for(let l of e){let c=n?b(l.system_sid)??"":"",m=r.get(`${b(l.kind)} ${c} ${b(l.package_or_infoarea)}`);m&&typeof l.total=="number"&&typeof l.members=="number"&&(m.count+=l.total-l.members)}let o=[...r.values()].sort((l,c)=>ge(l.domains[0],c.domains[0])||ge(l.name,c.name)||ge(l.sid,c.sid));return i.count?[...o,i]:o}function Mr(t){let n=t.next_cursor;return{hits:$(t.hits),next:t.has_more===!0&&typeof n=="number"?n:null}}var Er=t=>/^[\w./-]+$/.test(t)?t:`'${t.replaceAll("'","'\\''")}'`;function jr(t,n,e){let r=t.kind==="infoarea"?"--infoarea":"--package";return`erpl-adt catalog build --sid ${Er(n||"<SID>")} ${r} ${Er(t.name)} --format ${e}`}var Ss=1e3,cn=class{constructor(){this.lists=new Map;this.warnings=new Set}add(n){let e=JSON.parse(n);if(!N(e))throw new Error("the server sent no JSON document");this.head??=e;for(let[r,i]of Object.entries(e)){if(!Array.isArray(i)){this.head[r]||(this.head[r]=i);continue}if(r in this.head||(this.head[r]=[]),r==="warnings"){i.forEach(o=>this.warnings.add(String(o)));continue}let s=this.lists.get(r)??[];this.lists.set(r,s),i.length&&s.push(JSON.stringify(i).slice(1,-1))}}text(){let n=[...this.warnings].filter(r=>!(r.startsWith("tables is empty")&&this.lists.get("tables")?.length));return`{${Object.entries(this.head??{}).map(([r,i])=>{let s=r==="warnings"?JSON.stringify(n):Array.isArray(i)?`[${(this.lists.get(r)??[]).join(",")}]`:JSON.stringify(i);return`${JSON.stringify(r)}:${s}`}).join(",")}}`}};async function Dr(t,n,e,r){let i=n.format==="json"||n.format==="openmetadata",s=new cn,o=[],l=0,c,m;for(;;){let f=await t({...n,...e&&{limit:Ss},...l&&{offset:l}});m??=f;let g=typeof f.entity_count=="number"?f.entity_count:void 0;g!==void 0&&(c=(c??0)+g);let h=f.truncated===!0&&e?f.next_offset:void 0,x=typeof h=="number"&&h>l;if(f.truncated===!0&&!x)throw new Error(`the server sent only ${c} of ${f.total_entities} objects; narrow the scope`);let w=String(f.text??"");if(!x&&!l?o.push(w):i?s.add(w):o.push(l?w.slice(w.indexOf(`
`)+1):w),!x)break;l=h,r(c??l,Number(f.total_entities))}return{text:i&&l?s.text():o.join(""),filename:b(m.filename),mimeType:b(m.mime_type),count:c}}var Rs=500,As={infoarea:"InfoArea",package:"Package",all:"all objects, also those without package or InfoArea"};function Es(t,n,e){let r=URL.createObjectURL(new Blob([n],{type:e})),i=document.createElement("a");i.href=r,i.download=t,i.click(),setTimeout(()=>URL.revokeObjectURL(r))}var I=class extends k{constructor(){super(...arguments);this.entityId="";this.curation=!0;this.saving=!1;this.progress="";this.error="";this.bySystem=!1;this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async hits(e){if((await e.toolArguments?.("catalog_stats").catch(()=>[]))?.includes("scopes")){let o=await e.callTool("catalog_stats",{scopes:!0});return{hits:$(o.scopes),totals:$(o.scope_totals)}}let i=[],s;do{let o=Mr(await e.callTool("catalog_search",{query:"",max_results:Rs,cursor:s}));i.push(...o.hits),s=o.next??void 0}while(s!==void 0&&e===this.transport);return{hits:i}}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let{hits:r,totals:i}=await this.hits(e);if(e!==this.transport)return;let s=await e.toolArguments?.("catalog_export").catch(()=>[]);this.bySystem=!!s?.includes("system_sid");let o=Pr(r,this.bySystem,i);await this.preselect(e,o),this.scopes=o}catch(r){e===this.transport&&(this.error=r instanceof Error?r.message:String(r))}}async preselect(e,r){if(this.entityId)try{let i=await e.getEntity(this.entityId),s=i?.domain==="BW"?"infoarea":"package",o=i&&r.find(l=>l.name===i.packageOrInfoarea&&l.kind===s);o&&(this.selected=o.key)}catch{}}async download(e){let r=this.transport;if(!(!r||this.saving)){this.saving=!0,this.outcome=void 0;try{let i=this.format,s=await r.toolArguments?.("catalog_export").catch(()=>[]),o=i!=="mermaid"&&!!s?.includes("limit")&&s.includes("offset"),l=await Dr(w=>r.callTool("catalog_export",w),{...e.kind!=="all"&&{scope:{[e.kind]:e.name}},...this.bySystem&&e.kind!=="all"&&e.sid&&{system_sid:e.sid},format:i,include_curation:this.curation,max_chars:0},o,(w,O)=>this.progress=` ${w} of ${O}`),c=l.count,m=e.kind==="all"?"catalog":`catalog-${e.name}`,f=l.filename??`${m}.${i}`,g=l.text,h=f;r.saveFile?h=await r.saveFile(f,g):Es(f,g,l.mimeType??"text/plain");let x=c===void 0?"":` with ${c} ${c===1?"object":"objects"}`;this.outcome=h===null?{ok:!0,text:"Not saved"}:{ok:!0,text:`Saved ${h}${x}`}}catch(i){let s=i instanceof Error?i.message:String(i);this.outcome={ok:!1,text:/unknown tool|tool not found/i.test(s)?"This server cannot export the catalog itself; update erpl-adt, or use the command below.":`Export failed: ${s}`}}finally{this.saving=!1,this.progress=""}}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,r){let i=new Set(e.flatMap(s=>s.sids)).size>1;return a`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${e.map(s=>a`<label class="scope ${s.kind==="all"?"whole":""}">
            <input
              type="radio"
              name="scope"
              .value=${s.key}
              .checked=${s.key===r.key}
              @change=${()=>{this.selected=s.key,this.copied="no",this.outcome=void 0}}
            />
            <span class="name ${s.kind==="all"?"":"mono"}">${s.name}</span>
            <span class="meta">${As[s.kind]}</span>
            <span class="meta">${s.domains.join(", ")}</span>
            <span class="meta">${s.count} ${s.count===1?"object":"objects"}${s.count>s.members?`, ${s.members} listed in it`:""}</span>
            ${i?a`<span class="meta mono">${s.sid||(s.sids.length>1?"all systems":"")}</span>`:d}
          </label>`)}
      </div>
    </section>`}renderFormats(){return a`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${Or.map(e=>a`<label class="tile">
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
          @click=${()=>void this.download(e)}>${this.saving?`Exporting…${this.progress}`:"Download"}</button>
        ${this.outcome?a`<span role=${this.outcome.ok?"status":"alert"} class=${this.outcome.ok?"muted":"warn"}>
              ${this.outcome.text}</span>`:d}
      </div>
      ${r?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:d}
    </section>`}renderCommand(e){if(this.format==="csv"||e.kind==="all")return d;let r=e.sid||this.typedSid,i=jr(e,r,this.format);return a`<section>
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
    `}};I.styles=[S,oe,_`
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
    `],p([P({context:E,subscribe:!0}),v({attribute:!1})],I.prototype,"transport",2),p([v({attribute:"entity-id"})],I.prototype,"entityId",2),p([y()],I.prototype,"curation",2),p([y()],I.prototype,"saving",2),p([y()],I.prototype,"progress",2),p([y()],I.prototype,"outcome",2),p([y()],I.prototype,"scopes",2),p([y()],I.prototype,"error",2),p([y()],I.prototype,"selected",2),p([y()],I.prototype,"format",2),p([y()],I.prototype,"typedSid",2),p([y()],I.prototype,"copied",2),I=p([T("erpl-feed-export")],I);var Ke=(t,n,e=!1)=>n?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${t}</span>`:a`<span class=${e?"mono":""}>${t}</span>`,dn=t=>({rows:Pe(t),last:ln,lastHeader:"Relationship"});function Lt(t,n,e){let r=new Map;for(let i of t){let s=n==="from"?i.fromId:i.toId;r.set(s,Math.min(r.get(s)??1/0,i.depth??0))}return Pe(t.map(i=>({edge:i,side:n}))).map(i=>({row:i,hops:e(r.get(i.id))}))}function pn(t){let n=new Map(t.map(({row:e,hops:r})=>[e,r]));return{rows:[...n.keys()],last:e=>n.get(e),lastHeader:"Hops"}}var Nr=t=>pn(Lt(t,"from",String)),Lr=t=>pn(Lt(t,"to",String)),Ir=(t,n)=>pn([...Lt(t,"from",e=>`${e} up`),...Lt(n,"to",e=>`${e} down`)]);function Br(t,n,e,r){let i=e?t.rows.filter(s=>Dt(s,n,e)):t.rows;return{header:["Name","Type","Description",t.lastHeader],columns:[3,1,4,2],rows:lt(i,n).map(s=>{let o=s.name===null?"Not in the catalog":fe(s)===s.name?s.title??"":s.name;return{id:`${s.side} ${s.id}`,cells:[Ke(fe(s),s.unsure,s.name!==null),Ke(a`<erpl-type-badge code=${Oe(s,n)}></erpl-type-badge>`,s.unsure),Ke(o,s.unsure),Ke(t.last(s),s.unsure)],...s.name===null?{}:{onClick:()=>r(s.id)}}})}}function zr(t){return{header:["Field","Formula"],columns:[1,3],rows:t.map(n=>({id:n.name,cells:[Ke(n.name,!1,!0),Ke(n.formula,!1,!0)]}))}}var Os=8,un={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},upstream:{label:"Upstream",empty:"Nothing upstream of this entity"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},lineage:{label:"Lineage",empty:"No data flow is recorded for this entity"},drivers:{label:"Drivers",empty:"No calculated fields"}},ct=t=>t.out!==null||t.in!==null,Ps={graph:"Graph",table:"Table"},D=class extends k{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.view="";this.direction="both";this.depth=5;this.failure="";this.moreFailure="";this.loadingMore=!1;this.subtypes=new Map;this.needle="";this.users="";this.headerRequest=0;this.request=0}get current(){return le.includes(this.lens)?this.lens:"used-by"}get isFlow(){return this.current==="upstream"||this.current==="downstream"||this.current==="lineage"}get shownAs(){return this.view==="table"?"table":"graph"}willUpdate(e){let r=e.has("entityId")||e.has("transport");r&&this.loadEntity(),(r||["lens","direction","depth"].some(i=>e.has(i)))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let r=await this.transport.getEntity(this.entityId);if(e!==this.headerRequest)return;this.entity=r,r&&Se(this,pe,{title:r.technicalName})}catch{}}async fetch(e,r){let i=this.entityId;switch(r){case"used-by":case"depends-on":return{lens:r,...await this.page(e,r)};case"upstream":return{lens:r,lineage:await e.lineage(i,{maxDepth:this.depth,direction:"up"})};case"downstream":return{lens:r,lineage:await e.lineage(i,{maxDepth:this.depth})};case"lineage":{let s=c=>this.direction==="both"||this.direction===c?e.lineage(i,{maxDepth:this.depth,...c==="up"&&{direction:c}}):Promise.resolve(null),[o,l]=await Promise.all([s("up"),s("down")]);return{lens:r,up:o,down:l}}case"drivers":return{lens:r,fields:await e.driverTree(i)}}}async page(e,r,i){let s=this.entityId,o={edges:[],hasMore:!1,nextCursor:null},l=(f,g)=>g===null?Promise.resolve(o):f(g),c=i,m=[];do{let[f,g]=await Promise.all([l(h=>e.edgesFrom(s,h===void 0?{}:{cursor:h}),c?.out),l(h=>e.edgesTo(s,h===void 0?{}:{cursor:h}),c?.in)]);c={out:f.nextCursor,in:g.nextCursor},m=Et(r,f.edges,g.edges)}while(!m.length&&ct(c));return{neighbors:m,next:c}}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,this.needle="",this.users="",!(!this.transport||!this.entityId))try{let r=await this.fetch(this.transport,this.current);if(e!==this.request)return;this.data=r,this.complete(this.transport,r,e)}catch(r){e===this.request&&(this.failure=me(r))}}listed(e){switch(e.lens){case"used-by":case"depends-on":return dn(e.neighbors);case"upstream":return Nr(e.lineage.chain);case"downstream":return Lr(e.lineage.chain);case"lineage":return Ir(e.up?.chain??[],e.down?.chain??[]);case"drivers":return null}}async complete(e,r,i){let s=await Nt(e,this.listed(r)?.rows??[]);if(i===this.request&&s.size&&(this.subtypes=new Map([...this.subtypes,...s])),!(r.lens!=="downstream"||r.lineage.chain.length))try{let{neighbors:o,next:l}=await this.page(e,"used-by");i===this.request&&(this.users=`${dn(o).rows.length}${ct(l)?"+":""}`)}catch{}}async loadMore(){let e=this.data;if(!this.transport||!e||!("neighbors"in e)||!ct(e.next)||this.loadingMore)return;let r=this.request;this.loadingMore=!0,this.moreFailure="";try{let i=await this.page(this.transport,e.lens,e.next);if(r!==this.request)return;this.data={lens:e.lens,neighbors:[...e.neighbors,...i.neighbors],next:i.next},this.complete(this.transport,this.data,r)}catch(i){r===this.request&&(this.moreFailure=me(i))}r===this.request&&(this.loadingMore=!1)}show(e,r=this.view){this.lens=e,this.view=r,H(this,{name:"relate",id:this.entityId,lens:e,...r&&{view:r}})}async onViewKey(e){e.key!=="ArrowRight"&&e.key!=="ArrowLeft"||(e.preventDefault(),e.stopPropagation(),this.show(this.current,this.shownAs==="graph"?"table":"graph"),await this.updateComplete,this.renderRoot.querySelector('.views [aria-selected="true"]')?.focus())}async onTabKey(e){let r=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!r)return;e.preventDefault();let i=le[(le.indexOf(this.current)+r+le.length)%le.length];this.show(i),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return d;let r={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${j(r)} @click=${i=>L(this,i,r)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){if(e.lens==="drivers")return zr(e.fields);let r=i=>H(this,{name:"entity",id:i});return Br(this.listed(e),this.subtypes,this.needle,r)}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:d;let r=this.table(e),s=this.listed(e)?.rows.length??0,o="neighbors"in e&&ct(e.next);return a`
      ${s>Os?a`<input type="search" aria-label="Filter the list" placeholder="Filter ${o?`the ${s} loaded`:s} by name or type"
            .value=${this.needle} @input=${l=>this.needle=l.target.value} />`:d}
      ${Rt(e.lens,a`<erpl-divided-table .header=${r.header} .columns=${r.columns} .rows=${r.rows}
          empty-text=${this.needle?o?`No match in the ${s} loaded`:"No match":un[e.lens].empty}></erpl-divided-table>`)}
      ${this.users?a`<p class="after">No data flows on from here.
            <button type="button" class="link" @click=${()=>this.show("used-by")}>See Used by (${this.users})</button></p>`:d}
      ${(e.lens==="upstream"||e.lens==="downstream")&&e.lineage.truncated||e.lens==="lineage"&&(e.up?.truncated||e.down?.truncated)?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:d}
      ${"neighbors"in e&&ct(e.next)?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:d}
          </div>`:d}
    `}renderViews(){return this.isFlow?a`<div class="views" role="tablist" aria-label="View" @keydown=${this.onViewKey}>
      ${en.map(e=>a`<button role="tab" aria-selected=${String(e===this.shownAs)}
          tabindex=${e===this.shownAs?"0":"-1"} @click=${()=>this.show(this.current,e)}>
          ${Ps[e]}</button>`)}
    </div>`:d}renderPanel(){return!this.isFlow||this.shownAs==="table"?this.renderLens():a`<erpl-lineage-graph resizable entity-id=${this.entityId} depth=${this.depth}
      direction=${this.current==="downstream"?"down":this.current==="upstream"?"up":this.direction} .transport=${this.transport}>
      <div slot="fallback">${this.renderLens()}</div>
    </erpl-lineage-graph>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar">
        <div role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
          ${le.map(r=>a`<button role="tab" aria-selected=${String(r===e)}
              tabindex=${r===e?"0":"-1"} @click=${()=>this.show(r)}>${un[r].label}</button>`)}
        </div>
        ${this.renderViews()}
      </div>
      <div role="tabpanel" aria-label=${un[e].label}>${this.renderPanel()}</div>
    `}};D.styles=[S,_`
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
    `],p([v({attribute:"entity-id"})],D.prototype,"entityId",2),p([v()],D.prototype,"lens",2),p([v()],D.prototype,"view",2),p([v()],D.prototype,"direction",2),p([v({type:Number})],D.prototype,"depth",2),p([P({context:E,subscribe:!0}),v({attribute:!1})],D.prototype,"transport",2),p([y()],D.prototype,"entity",2),p([y()],D.prototype,"data",2),p([y()],D.prototype,"failure",2),p([y()],D.prototype,"moreFailure",2),p([y()],D.prototype,"loadingMore",2),p([y()],D.prototype,"subtypes",2),p([y()],D.prototype,"needle",2),p([y()],D.prototype,"users",2),D=p([T("erpl-relationships")],D);function Ms(t){let n=Te(t);return n?`${kt(n,new Date)} ${rt(t)}`:t}function Fr(t,n){if(t==="ok"||t==="")return d;let e=t.charAt(0).toUpperCase()+t.slice(1);return a`<erpl-pill slot=${n??d} kind="warning">${e}</erpl-pill>`}var Ur=t=>t.finishedAt||t.startedAt,ve=class extends k{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[r,i]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:r,runs:i})}catch(r){e===this.transport&&(this.error=r instanceof Error?r.message:String(r))}}renderStrip(e){let r=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${r.map(([i,s,o])=>a`<div class="stat">
          <div class="caps">${i.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${s}</div>
        </div>`)}
    </div>`}warningCount({warnings:e,warningCount:r}){return r?a`<span style="color:var(--warning-ink);font-weight:600">${r}
      ${r===1?"warning":"warnings"}</span>`:d}notes({warnings:e,warningCount:r,incompleteScopes:i}){let s=r-e.length;if(!(!e.length&&!i.length))return a`${e.map(o=>a`<div>${o.count>1?`${o.count} × `:""}${o.message}</div>`)}
    ${s>0?a`<div>${s} more not listed</div>`:d}
    ${i.length?a`<div>Not read completely: ${i.map(be).join(" · ")}</div>`:d}`}renderRuns(e){let r=e.map(i=>({id:i.id,detail:this.notes(i),cells:[a`<span class="mono">${ne(Ur(i))}</span>`,a`<span title=${i.scope}>${be(i.scope)}</span>`,a`<span class="muted">${i.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${In(i)}</span>${Fr(i.status)}${this.warningCount(i)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[3,3,2,4]}
        .rows=${r}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${Ms(Ur(e))} · ${be(e.scope)}`:""}>
        ${e?Fr(e.status,"pill"):d}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:d}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:d}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:d}
    `}};ve.styles=[S,oe,_`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([P({context:E,subscribe:!0}),v({attribute:!1})],ve.prototype,"transport",2),p([y()],ve.prototype,"data",2),p([y()],ve.prototype,"error",2),ve=p([T("erpl-sync-status")],ve);var X=class extends k{constructor(){super();this.route={name:"discover"};this.sidebar=new re({name:"width.sidebar",initial:220,min:160,max:()=>Math.min(400,(this.clientWidth||window.innerWidth)-600)});new he(this,[this.sidebar]),this.addEventListener(tn,e=>{e.stopPropagation();let{route:r}=e.detail;this.leaves(r)?this.ask({proceed:()=>this.go(r)}):this.router?.navigate(r)}),this.addEventListener(pe,e=>this.name(e.detail.title))}unsaved(){return!!this.renderRoot?.querySelector("erpl-curate")?.dirty}leaves(e){return!(e.name==="curate"&&this.route.name==="curate"&&e.id===this.route.id)&&this.unsaved()}confirmLeave(){return this.unsaved()?new Promise(e=>this.ask({proceed:()=>e(!0),keep:()=>e(!1)})):Promise.resolve(!0)}ask(e){if(this.question?.keep?.(),!this.question){let r=document.activeElement;for(;r?.shadowRoot?.activeElement;)r=r.shadowRoot.activeElement;this.returnFocus=r}this.question=e}answer(e){let r=this.question;this.question=void 0,e?r?.proceed():r?.keep?.()}go(e){this.route=e,this.router?.navigate(e)}name(e){document.title=e?`${e} · erpl-adt catalog`:"erpl-adt catalog"}show(e){this.route=e,e.name==="sync"?this.name("Sync status"):e.name==="feed"?this.name("Export"):e.name==="discover"&&this.name(e.domain??"")}connectedCallback(){super.connectedCallback(),this.router=new wt,this.route=this.router.route,this.router.guard((e,r)=>this.leaves(e)?(this.ask({proceed:r}),!0):!1),this.router.subscribe(e=>this.show(e)),this.show(this.route)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}updated(){this.style.setProperty("--sidebar-width",`${this.sidebar.size}px`);let e=this.renderRoot.querySelector("dialog");e&&!e.open?(e.showModal(),e.querySelector(".keep").focus()):!e&&this.returnFocus&&(this.returnFocus.isConnected&&this.returnFocus.focus(),this.returnFocus=void 0)}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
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
          view=${e.view??""}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${e.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export entity-id=${e.entity??""}></erpl-feed-export>`}}};X.styles=[S,_`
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
    `],p([Zt({context:E}),v({attribute:!1})],X.prototype,"transport",2),p([y()],X.prototype,"route",2),p([y()],X.prototype,"question",2),X=p([T("erpl-app-shell")],X);var Hr=t=>Object.entries(C(t)??{}).flatMap(([n,e])=>{let r=u(e);return r===null?[]:[[n,r]]});function js(t){let n=u(t.low),e=u(t.high),r=[n,e].filter(Boolean).join(" – "),i=[u(t.op),r].filter(Boolean).join(" ");return{field:u(t.field)??u(t.name)??"",condition:i&&`${A(t.excluding)?"not ":""}${i}`,selected:A(t.selected)??!1,routine:u(t.routine)}}function Vr(t){let n=C(t.dtp_settings);return n?{type:u(n.dtp_type),sourceName:u(n.source_name),sourceType:u(n.source_type),sourceSystem:u(n.source_system),targetName:u(n.target_name),targetType:u(n.target_type),updateMode:u(n.request_selection_mode),semanticGroup:z(n.semantic_groups),filterRoutine:u(n.filter_routine),settings:[n.extraction,n.execution,n.runtime,n.error_handling,n.dtp_execution,n.settings].flatMap(Hr).map(([e,r])=>[at(e),Pt(r)]),flow:$(C(n.definition)?.program_flow).map(e=>u(e.name)??u(e.id)??"").filter(Boolean),filters:$(t.dtp_filters).sort((e,r)=>(R(e.ordinal)??0)-(R(r.ordinal)??0)).map(js)}:null}var Ds={true:"Yes",false:"No"},Ns={real_time:"Real-time delta",gen_delta_field:"Generic delta field",gen_delta_type:"Generic delta type",decimal_character:"Decimal character"},Ls=new Map([["D","Transaction data"],["TRAN","Transaction data"],["ATTR","Master data attributes"],["TEXT","Texts"],["HIER","Hierarchies"]]),Is=new Map([["ASCIICONV","Text file"]]),qr=(t,n)=>t&&n.has(t)?`${n.get(t)} (${t})`:t,Bs=t=>t.replace(/^#\/\/\/[^/]*\//,"");function Jr(t){let n=C(t.rsds_settings);if(!n)return null;let e=C(n.adapter),r=C(n.delta),i=$(e?.generic_property).map(s=>`${u(s.attribute)}=${u(s.value)??""}`);return{sourceSystem:u(n.source_system),type:qr(u(n.rsds_type),Ls),deltaProcess:u(n.delta_process),applicationComponent:u(n.application_component),adapter:e&&([qr(u(e.name)??u(e.kind),Is),...i].filter(Boolean).join(" · ")||null),delta:[r?.properties,r?.generic_delta,r?.conversion].flatMap(Hr).filter(([s,o])=>!(s==="delta"&&o===n.delta_process)).map(([s,o])=>[Ns[s]??at(s),Ds[o]??Bs(o)]),segments:$(n.segments).map(s=>({id:u(s.id)??"",description:u(s.description),psaVersion:u(C(s.technical_segment_info)?.psa_version),dateFrom:u(s.date_from_field),dateTo:u(s.date_to_field),language:u(s.language_field)})),fields:$(t.rsds_fields).map(s=>({name:u(s.name)??"",dataType:u(s.data_type),conversion:u(s.conversion_routine),transfer:A(s.transfer)}))}}var Kr=["rows","columns","free"],Gr={Equal:"=",NotEqual:"<>",GreaterThan:">",GreaterEqual:">=",LessThan:"<",LessEqual:"<=",TopN:"top",BottomN:"bottom",TopPercent:"top %",BottomPercent:"bottom %"},We=t=>u(C(t.description)?.value);function hn(t){return[...$(t.members),...$(t.child_members)].flatMap(n=>[n,...hn(n)])}function zs(t){let n=e=>{let r=u(C(t[`${e}_value`])?.value);if(r===null)return null;let i=u(t[`${e}_value_desc`]);return i&&i!==r?`${r} (${i})`:r};return[n("from"),n("to")].filter(Boolean).join(" – ")}function Qr(t){let n=u(t.operator)??"Equal",e=zs(t),r=n==="Between"?"":Gr[n]??n;return`${A(t.exclude)?"not ":""}${[r,e].filter(Boolean).join(" ")}`}function Fs(t){return $(C(t.default_values)?.selections).flatMap(e=>$(e.tokens).map(Qr))}function Us(t,n){let e=u(C(t.first_member)?.member),r=R(t.alert_level);return[e&&n.get(e),Qr(t),r===null?null:`(alert ${r})`].filter(Boolean).join(" ")}function qs(t,n){return $(t.conditions).map((e,r)=>({name:We(e)??`Condition ${r+1}`,active:A(e.active)??!0,rules:$(e.tokens).map(i=>Us(i,n))}))}var mn=["good","critical","bad"];function Wr(t,n,e){let[r,i]=[n,e].map(s=>s==="#"?null:s);return t==="Between"?r&&i?`${r} to ${i}`:r?`from ${r}`:`up to ${i??""}`:`${Gr[t??"Equal"]??t} ${r??""}`.trim()}function Hs(t){let n=/^([a-z]+)([1-3])$/i.exec(u(t)??""),e=n?mn.indexOf(n[1].toLowerCase()):-1;if(n&&e>=0)return{rank:e*3+Number(n[2]),severity:mn[e]};let r=R(t);return{rank:r,severity:r===null?null:mn[Math.floor((r-1)/3)]??null}}function Vs(t,n,e){return Array.isArray(t.exceptions)?$(t.exceptions).map((r,i)=>({name:u(r.description)??`Exception ${i+1}`,active:A(r.active)??!0,keyFigures:$(r.key_figures).map(s=>u(s.name)??u(s.key_figure)??u(s.id)??""),levels:$(r.levels).map(s=>({rank:R(s.rank),severity:u(s.severity),range:Wr(u(s.operator),u(s.low),u(s.high))}))})):$(n.exceptions).map((r,i)=>{let s=$(r.tokens),o=[C(r.defined_cell_first_struc),...s.map(l=>C(l.first_member))].map(l=>e.get(u(l?.member)??"")).filter(l=>!!l);return{name:We(r)??`Exception ${i+1}`,active:A(r.active)??!0,keyFigures:[...new Set(o)],levels:s.map(l=>({...Hs(l.alert_level),range:Wr(u(l.operator),u(C(l.from_value)?.value),u(C(l.to_value)?.value))}))}})}function Yr(t){if(!Array.isArray(t.query_components))return null;let n=$(t.query_components).sort((h,x)=>(R(h.ordinal)??0)-(R(x.ordinal)??0)),e=C(n.find(h=>h.role==="component")?.definition)??{},r=C(e.main_component)??{},i=$(e.sub_components),s=h=>u(h.component_type)??"",o=new Map,l=new Map;for(let h of Kr)for(let x of $(r[h])){let w=u(x.info_object_name);w&&o.set(`${h}/${w}`,x);for(let O of hn(x)){let W=u(O.id),se=We(O);W&&se&&l.set(W,se)}}let c=Kr.flatMap(h=>n.filter(x=>x.role===h).map(x=>{let w=u(x.name)??"",O=o.get(`${h}/${w}`),W=O?.kind==="CustomDimension",se=O&&W?hn(O).map(We).filter(Boolean).join(", "):"",bn=O?We(O):null;return{axis:h,name:w,structure:W,title:se?[bn,se].filter(Boolean).join(": "):bn}})),m=n.filter(h=>h.role==="filter"&&u(h.formula)!==null).map(h=>({name:u(h.name)??"",condition:u(h.formula),kind:C(h.attributes)?.usageType==="asFilter"?"Fixed":"Default"})),f=n.filter(h=>s(h)==="VARIABLE").map(h=>{let x=u(h.name)??"",w=i.find(O=>O.technical_name===x)??{};return{name:x,description:We(w),infoObject:u(w.info_object)??u(C(h.attributes)?.infoObject),type:u(w.type),represents:u(w.represents),inputType:u(w.input_type),processing:u(w.proc_type),defaults:Fs(w)}}),g=n.filter(h=>s(h)==="RESTRICTEDMEASURE"||s(h)==="CALCULATEDMEASURE"||(h.role==="member"||h.role==="definition")&&(s(h)==="selection"||s(h)==="formula")).map(h=>{let x=u(h.formula),w=s(h)==="RESTRICTEDMEASURE"||s(h)==="selection"&&(Array.isArray(h.restrictions)||!!x?.includes(" WHERE ")),O=u(h.exception_aggregation),W=u(h.exception_ref_iobj);return{name:u(h.name)??"",kind:w?"restricted":s(h)==="selection"?"basic":"calculated",definition:x,exception:O&&[O,W].filter(Boolean).join(" by ")}});return{infoProvider:u(e.info_provider),characteristics:c,filters:m,variables:f,keyFigures:g,conditions:qs(r,l),exceptions:Vs(e,r,l)}}function Js(t){return{periods:R(t.periods),calculationType:u(t.calculation_type),stockKeyfigure:u(t.stock_keyfigure),demandKeyfigure:u(t.demand_keyfigure),timeGranularity:u(t.time_granularity)}}function Ks(t){let n=C(t.infoobject);if(!n)return null;let e=C(n.stock_coverage),r=u(n.iobj_type),i=u(n.inventory_type);return{iobjType:r,aggregation:u(n.aggregation),exceptionAggregation:u(n.exception_aggregation),exceptionRefIobj:u(n.exception_ref_iobj),unitIobj:u(n.unit_iobj),fixedUnit:u(n.fixed_unit),fixedCurrency:u(n.fixed_currency),decimals:R(n.decimals),inventoryType:i,inflowIobj:u(n.inflow_iobj),outflowIobj:u(n.outflow_iobj),valueChangeIobj:u(n.value_change_iobj),stockCoverage:e&&Js(e),hasMasterData:A(n.has_master_data),hasTexts:A(n.has_texts),textsLanguageDependent:A(n.texts_language_dependent),textsTimeDependent:A(n.texts_time_dependent),hasHierarchies:A(n.has_hierarchies),hierarchyTimeDependency:u(C(n.hierarchy_props)?.time_dependency),compounding:z($(t.iobj_compounding).map(s=>s.compound_iobj)),attributes:$(t.iobj_attributes).map(s=>({name:u(s.attribute_iobj)??"",type:u(s.attr_type),timeDependent:A(s.time_dependent),navName:u(s.nav_name)})),isKeyFigure:r==="KYF",isNonCumulative:i==="1"||i==="2"}}var Zr={activate_data:["Activate data","activateData"],write_changelog:["Write change log","writeChangelog"],unique_records:["Unique data records","uniqueDataRecords"],direct_update:["Direct update","directUpdate"],planning_mode:["Planning mode","planningMode"],is_ncum:["Non-cumulative key figures","isNcum"],snapshot:["Snapshot scenario","snapShotScenario"],cube_delta_only:["Cube delta only","cubeDeltaOnly"]};function Ws(t){let n=C(t.adso_settings);if(!n)return null;let e=new Set(["ncumtim",...Object.values(Zr).map(([,s])=>s)]),r=[];for(let[s,[o]]of Object.entries(Zr)){let l=A(n[s]);l!==null&&r.push({label:o,value:l?"Yes":"No"})}let i=u(n.ncum_time);i!==null&&r.push({label:"Non-cumulative time characteristic",value:i});for(let[s,o]of Object.entries(C(n.settings)??{})){let l=u(o);!e.has(s)&&l!==null&&r.push({label:at(s),value:Pt(l)})}return{modelType:u(n.model_type),rows:r}}function Gs(t){let n={};for(let[e,r]of Object.entries(t)){let i=u(r);i!==null&&(n[e]=i)}return n.join_type===n.joinType&&delete n.join_type,{leftFields:z(t.left_fields),rightFields:z(t.right_fields),properties:n}}function Qs(t){return["hcpr_settings","hcpr_nodes","hcpr_inputs","hcpr_mappings"].some(e=>e in t)?{nodes:$(t.hcpr_nodes).map(e=>({name:u(e.node)??"",type:u(e.node_type),isDefault:A(e.is_default)??!1,joins:$(e.joins).map(Gs)})),inputs:$(t.hcpr_inputs).map(e=>({node:u(e.node)??"",input:u(e.input)??"",alias:u(e.alias),provider:u(e.provider),providerType:u(e.provider_type)})),mappings:$(t.hcpr_mappings).map(e=>({node:u(e.node)??"",input:u(e.input)??"",target:u(e.target_field)??"",source:u(e.source_field),constant:typeof e.constant=="string"?e.constant:null,isNull:A(e.is_null)??!1}))}:null}function Ys(t){if(!["trfn_settings","trfn_rules","trfn_routines"].some(r=>r in t))return null;let e=C(t.trfn_settings);return{sourceName:u(e?.source_name),sourceType:u(e?.source_type),targetName:u(e?.target_name),targetType:u(e?.target_type),rules:$(t.trfn_rules).map(r=>({ruleId:u(r.rule_id),groupId:u(r.group_id),ruleType:u(r.rule_type),kind:u(r.kind),sourceFields:z(r.source_fields),targetFields:z(r.target_fields),formula:u(r.formula),constant:u(r.constant),lookupObject:u(r.lookup_object),lookupType:u(r.lookup_type),routineClass:u(r.routine_class),routineMethod:u(r.routine_method)})),routines:$(t.trfn_routines).map(r=>({kind:u(r.kind),className:u(r.class_name),method:u(r.method),field:u(r.field),source:u(r.abap_source)}))}}function Zs(t){let n=C(Array.isArray(t)?t[0]:t);return n?u(n.reason)??"the system does not serve it":null}function Xr(t){if(!N(t))return null;let n=z(t.unknown_parts);return{raw:t,infoObject:Ks(t),adso:Ws(t),hcpr:Qs(t),trfn:Ys(t),query:Yr(t),dtp:Vr(t),rsds:Jr(t),providerFields:$(t.provider_fields).map(e=>({name:u(e.name)??"",infoObject:u(e.info_object),dimension:u(e.dimension),role:u(e.role),aggregation:u(e.aggregation)})),detailsUnavailable:Zs(t.details_unavailable),schemaComplete:A(t.schema_complete)??!0,unknownParts:n,unknownPartsTotal:R(t.unknown_parts_total)??n.length}}function Xs(t){let n=C(t?.exception_aggregation),e=u(n?.type);if(!n||e===null)return null;let r=z(n.ref_characteristics),i=r.length?r.join(", "):u(n.ref_characteristic);return i===null?e:`${e} by ${i}`}function eo(t){let n=C(t.annotations);return{name:b(t.name)??"",dataType:b(t.data_type),role:b(t.role),description:b(t.description),length:R(t.length),decimals:R(t.decimals),aggregation:b(t.aggregation),unit:b(t.unit),formula:b(t.formula),isKey:A(t.is_key)??!1,checkTable:b(t.check_table),fixedValues:Array.isArray(t.fixed_values)?t.fixed_values:null,sourceExpression:b(t.source_expression),annotations:Array.isArray(t.annotations)?t.annotations:null,notes:n,exceptionAggregation:Xs(n),nonCumulative:n?.non_cumulative===!0}}function It(t){let n=b(t.biz_curated_by),e=b(t.biz_curated_at);return{id:b(t.id)??"",domain:b(t.domain)??"",objectType:b(t.object_type)??"",objectSubtype:b(t.object_subtype),technicalName:b(t.technical_name)??"",displayName:b(t.display_name)??"",packageOrInfoarea:b(t.package_or_infoarea),bizDefinition:b(t.biz_definition),bizOwner:b(t.biz_owner),bizLob:b(t.biz_lob),bizConfidentiality:b(t.biz_confidentiality),bizCuratedBy:n,bizCuratedAt:e,extractedAt:b(t.extracted_at),changedAt:b(t.changed_at),sourceTable:b(t.source_table),fields:$(t.fields).map(eo),bw:Xr(t.bw),isCurated:n!==null||e!==null}}function to(t){let n=It(t);return{...n,isCurated:n.isCurated||t.curated===!0}}function ei(t){return{hits:$(t.hits).map(n=>({entity:to(n),score:typeof n.score=="number"?n.score:0,similar:typeof n.curated=="boolean"&&typeof n.score=="number"&&n.score<=100})),hasMore:A(t.has_more)??!1,nextCursor:R(t.next_cursor)}}function ti(t){return{id:b(t.id)??"",fromId:b(t.from_id)??"",toId:b(t.to_id)??"",kind:b(t.kind)??"",kinds:z(t.kinds).length?z(t.kinds):[b(t.kind)??""],fromSubtype:b(t.from_subtype)??b(t.from_object_subtype),toSubtype:b(t.to_subtype)??b(t.to_object_subtype),resolution:b(t.resolution)??"",detail:C(t.detail),depth:R(t.depth),fromTechnicalName:b(t.from_technical_name),fromObjectType:b(t.from_object_type),fromDisplayName:b(t.from_display_name),toTechnicalName:b(t.to_technical_name),toObjectType:b(t.to_object_type),toDisplayName:b(t.to_display_name)}}function gn(t){return{edges:$(t.edges).map(ti),hasMore:A(t.has_more)??!1,nextCursor:R(t.next_cursor)}}function fn(t){return{chain:$(t.chain).map(ti),truncated:A(t.truncated)??!1,truncatedBy:b(t.truncated_by)}}function ni(t){return $(t.fields).map(n=>({name:b(n.name)??"",formula:b(n.formula)??""}))}function no(t){return{id:b(t.id)??"",startedAt:b(t.started_at)??"",finishedAt:b(t.finished_at)??"",mode:b(t.mode)??"",scope:b(t.scope)??"",added:R(t.added)??0,changed:R(t.changed)??0,removed:R(t.removed)??0,unchanged:R(t.unchanged)??0,status:b(t.status)??"",warnings:(Array.isArray(t.warnings)?t.warnings:[]).flatMap(ro),warningCount:R(t.warning_count)??(Array.isArray(t.warnings)?t.warnings.length:0),incompleteScopes:z(t.incomplete_scopes)}}function ro(t){if(typeof t=="string")return[{message:t,count:1}];let n=C(t),e=b(n?.message);return e===null?[]:[{message:e,count:R(n?.count)??1}]}function ri(t){return $(t.runs).map(no)}function ii(t){let n=C(t.cache_last_run);return{entityCount:R(t.entity_count)??0,fieldCount:R(t.field_count)??0,edgeCount:R(t.edge_count)??0,unresolvedEdgeCount:R(t.unresolved_edge_count)??0,curatedEntityCount:R(t.curated_entity_count)??0,schemaVersion:R(t.schema_version)??0,systemSid:b(t.system_sid),systemSids:Array.isArray(t.system_sids)?t.system_sids.map(String):[],cacheSyncedAt:b(t.cache_synced_at),cacheSyncedScope:b(t.cache_synced_scope),cacheLastRun:n&&{finishedAt:b(n.finished_at)??"",scope:b(n.scope)??"",status:b(n.status)??""}}}function si(t){return{domain:b(t.domain)??"",objectType:b(t.object_type)??"",count:R(t.count)??0}}function oi(t){return $(t.types).map(si)}function ai(t){return $(t.subtypes).map(n=>({...si(n),objectSubtype:b(n.object_subtype)??""}))}function li(t){return{svg:b(t.svg),renderer:b(t.renderer)??"none",reason:b(t.reason),nodes:$(t.nodes).map(n=>({id:b(n.id)??"",technicalName:b(n.technical_name)??"",objectType:b(n.object_type)??"",subtype:b(n.subtype)??"",displayName:b(n.display_name)??"",depth:R(n.depth)??0})),edges:$(t.edges).map(n=>({fromId:b(n.from_id)??"",toId:b(n.to_id)??"",kind:b(n.kind)??""})),truncated:A(t.truncated)??!1,omitted:{upstream:R(C(t.omitted)?.upstream)??0,downstream:R(C(t.omitted)?.downstream)??0}}}var B=class extends Error{constructor(e,r,i){super(r);this.kind=e;this.name="CatalogError";this.code=i}};function ci(t){let{code:n,message:e}=t??{};return new B("rpc",typeof e=="string"?e:"Unknown MCP error",typeof n=="number"?n:void 0)}function di(t){if(t instanceof B)return t;let n=t instanceof Error?t.message:String(t);return new B("transport",n)}var io=t=>Object.fromEntries(Object.entries(t).filter(([,n])=>n!==void 0));function so(t){let n=Array.isArray(t.content)?t.content[0]:void 0,e=N(n)&&typeof n.text=="string"?n.text:"The tool failed";try{let r=JSON.parse(e),i=N(r)&&N(r.error)?r.error:r;if(N(i)&&typeof i.message=="string")return new B("tool",i.message)}catch{}return new B("tool",e)}function oo(t){if(!N(t))throw new B("protocol","Empty response from the MCP server");if(t.isError===!0)throw so(t);if(N(t.structuredContent))return t.structuredContent;let n=Array.isArray(t.content)?t.content[0]:void 0;if(N(n)&&typeof n.text=="string"){try{let e=JSON.parse(n.text);if(N(e))return e}catch{}throw new B("protocol","The tool returned no JSON object")}throw new B("protocol","The tool returned no content")}var Bt=class{constructor(){this.revision=0;this.invalidated=new Set}onInvalidate(n){return this.invalidated.add(n),()=>this.invalidated.delete(n)}invalidate(){this.revision+=1;for(let n of[...this.invalidated])n()}async toolArguments(n){let e=await this.rpc?.("tools/list",{}),r=$(N(e)?e.tools:void 0).find(i=>i.name===n);return Object.keys(C(C(r?.inputSchema)?.properties)??{})}async callTool(n,e={}){return oo(await this.toolsCall(n,io(e)))}async search(n,e={}){return ei(await this.callTool("catalog_search",{query:n,mode:e.mode,max_results:e.maxResults,cursor:e.cursor,domain:e.domain,object_type:e.objectType,subtype:e.objectSubtype,curated_only:e.curatedOnly}))}async getEntity(n){try{return It(await this.callTool("catalog_get",{id:n,sections:["all"]}))}catch(e){if(e instanceof B&&e.message.startsWith("No entity with id"))return null;throw e}}async edgesTo(n,e={}){let r={id:n,direction:"in",max_results:e.maxResults,cursor:e.cursor};return gn(await this.callTool("catalog_edges",r))}async edgesFrom(n,e={}){return gn(await this.callTool("catalog_edges",{id:n,kinds:e.kinds?.length?e.kinds:void 0,max_results:e.maxResults,cursor:e.cursor}))}async lineage(n,e={}){let r={id:n,max_depth:e.maxDepth,direction:e.direction},i=await this.callTool("catalog_lineage",r),s=fn(i);for(;i.has_more===!0;)i=await this.callTool("catalog_lineage",{...r,cursor:i.next_cursor}),s.chain.push(...fn(i).chain);return s}async lineageDiagram(n,e={}){let{direction:r,maxDepth:i,variant:s}=e,o={id:n,direction:r,max_depth:i,variant:s,include_svg:!0};return li(await this.callTool("catalog_lineage_diagram",o))}async driverTree(n){return ni(await this.callTool("catalog_driver_tree",{id:n}))}async syncStatus(n={}){let e={max_results:n.maxResults};return ri(await this.callTool("catalog_sync_status",e))}async stats(){let n=ii(await this.callTool("catalog_stats")),e=this.syncedAt!==void 0&&n.cacheSyncedAt!==this.syncedAt;return this.syncedAt=n.cacheSyncedAt,e&&this.invalidate(),n}async objectTypes(n){let e={query:n||void 0};return oi(await this.callTool("catalog_object_types",e))}async objectSubtypes(n){let e={query:n||void 0};return ai(await this.callTool("catalog_object_subtypes",e))}async annotate(n,e){let{definition:r,owner:i,lob:s,confidentiality:o}=e;await this.callTool("catalog_annotate",{id:n,definition:r,owner:i,lob:s,confidentiality:o}),this.invalidate()}};var pi="erpl-adt.token",zt=class{constructor(n=window){this.page=n;this.memory="";this.takeFromAddress()}get(){this.takeFromAddress();try{return this.page.sessionStorage.getItem(pi)??this.memory}catch{return this.memory}}ask(n){let e=this.get();return e&&e!==n?Promise.resolve(e):(this.asking??=this.prompt(n!=="").finally(()=>{this.asking=void 0}),this.asking)}keep(n){this.memory=n;try{this.page.sessionStorage.setItem(pi,n)}catch{}}takeFromAddress(){let{pathname:n,search:e,hash:r}=this.page.location,i=r.replace(/^#/,"").split("&"),s=i.find(c=>c.startsWith("token="));if(s===void 0)return;let o=i.filter(c=>!c.startsWith("token=")).join("&");this.page.history.replaceState(this.page.history.state,"",`${n}${e}${o?`#${o}`:""}`);let l=s.slice(6);try{l=decodeURIComponent(l)}catch{}l&&this.keep(l)}prompt(n){let e=this.page.document,r=e.createElement("dialog");r.setAttribute("data-erpl-token",""),r.setAttribute("aria-label","Access token");let i=e.createElement("form"),s=e.createElement("p");s.textContent=n?"That access token was not accepted. Enter the one the server was started with.":"This catalog needs an access token. Enter the one the server was started with.";let o=e.createElement("input");o.type="password",o.required=!0,o.autocomplete="off",o.setAttribute("aria-label","Access token");let l=e.createElement("button");return l.type="submit",l.textContent="Open catalog",i.append(s,o,l),r.append(i),e.body.append(r),new Promise(c=>{let m=!1,f=g=>{m||(m=!0,r.remove(),g&&this.keep(g),c(g))};i.addEventListener("submit",g=>{g.preventDefault();let h=o.value.trim();h&&f(h)}),r.addEventListener("cancel",()=>f(null)),r.addEventListener("close",()=>f(null)),typeof r.showModal=="function"?r.showModal():r.setAttribute("open",""),o.focus()})}};var ao=3e5,Ft=class extends Bt{constructor(e={}){super();this.nextId=1;this.url=`${(e.baseUrl??"").replace(/\/+$/,"")}/mcp`,this.fetch=e.fetch??((r,i)=>fetch(r,i)),this.timeoutMs=e.timeoutMs??3e4,this.tokens=e.tokens??(!e.baseUrl&&!e.fetch&&typeof window<"u"?new zt:void 0)}async post(e,r,i,s){try{let o=await this.fetch(this.url,{method:"POST",headers:{"Content-Type":"application/json",...s?{Authorization:`Bearer ${s}`}:{}},body:JSON.stringify({jsonrpc:"2.0",id:this.nextId++,method:e,params:r}),signal:AbortSignal.timeout(i)});return{response:o,body:await o.text()}}catch(o){throw di(o)}}toolsCall(e,r){let i=e==="catalog_export"?Math.max(this.timeoutMs,ao):this.timeoutMs;return this.send("tools/call",{name:e,arguments:r},i)}rpc(e,r){return this.send(e,r,this.timeoutMs)}async send(e,r,i){let s=this.tokens?.get()??"",{response:o,body:l}=await this.post(e,r,i,s);for(;o.status===401&&this.tokens;){let m=await this.tokens.ask(s);if(m===null)break;s=m,{response:o,body:l}=await this.post(e,r,i,s)}if(o.status===401&&this.tokens)throw new B("transport","The catalog server needs an access token");let c;try{c=JSON.parse(l)}catch{}if(c?.error)throw ci(c.error);if(!o.ok)throw new B("transport",`The catalog server answered HTTP ${o.status}`);if(!c)throw new B("protocol","The catalog server did not answer with JSON");return c.result}};var ui=document.querySelector("erpl-app-shell");ui instanceof X&&(ui.transport=new Ft);
