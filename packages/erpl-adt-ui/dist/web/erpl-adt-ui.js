var pn=Object.defineProperty;var un=Object.getOwnPropertyDescriptor;var u=(t,r,e,n)=>{for(var s=n>1?void 0:n?un(r,e):r,o=t.length-1,i;o>=0;o--)(i=t[o])&&(s=(n?i(r,e,s):i(s))||s);return n&&s&&pn(r,e,s),s};var Me=globalThis,Ie=Me.ShadowRoot&&(Me.ShadyCSS===void 0||Me.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,it=Symbol(),Et=new WeakMap,Se=class{constructor(r,e,n){if(this._$cssResult$=!0,n!==it)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=r,this.t=e}get styleSheet(){let r=this.o,e=this.t;if(Ie&&r===void 0){let n=e!==void 0&&e.length===1;n&&(r=Et.get(e)),r===void 0&&((this.o=r=new CSSStyleSheet).replaceSync(this.cssText),n&&Et.set(e,r))}return r}toString(){return this.cssText}},jt=t=>new Se(typeof t=="string"?t:t+"",void 0,it),k=(t,...r)=>{let e=t.length===1?t[0]:r.reduce((n,s,o)=>n+(i=>{if(i._$cssResult$===!0)return i.cssText;if(typeof i=="number")return i;throw Error("Value passed to 'css' function must be a 'css' function result: "+i+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(s)+t[o+1],t[0]);return new Se(e,t,it)},Nt=(t,r)=>{if(Ie)t.adoptedStyleSheets=r.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of r){let n=document.createElement("style"),s=Me.litNonce;s!==void 0&&n.setAttribute("nonce",s),n.textContent=e.cssText,t.appendChild(n)}},at=Ie?t=>t:t=>t instanceof CSSStyleSheet?(r=>{let e="";for(let n of r.cssRules)e+=n.cssText;return jt(e)})(t):t;var{is:mn,defineProperty:hn,getOwnPropertyDescriptor:fn,getOwnPropertyNames:gn,getOwnPropertySymbols:vn,getPrototypeOf:bn}=Object,Le=globalThis,Dt=Le.trustedTypes,yn=Dt?Dt.emptyScript:"",xn=Le.reactiveElementPolyfillSupport,Ae=(t,r)=>t,Oe={toAttribute(t,r){switch(r){case Boolean:t=t?yn:null;break;case Object:case Array:t=t==null?t:JSON.stringify(t)}return t},fromAttribute(t,r){let e=t;switch(r){case Boolean:e=t!==null;break;case Number:e=t===null?null:Number(t);break;case Object:case Array:try{e=JSON.parse(t)}catch{e=null}}return e}},Ue=(t,r)=>!mn(t,r),Pt={attribute:!0,type:String,converter:Oe,reflect:!1,useDefault:!1,hasChanged:Ue};Symbol.metadata??=Symbol("metadata"),Le.litPropertyMetadata??=new WeakMap;var G=class extends HTMLElement{static addInitializer(r){this._$Ei(),(this.l??=[]).push(r)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(r,e=Pt){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(r)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(r,e),!e.noAccessor){let n=Symbol(),s=this.getPropertyDescriptor(r,n,e);s!==void 0&&hn(this.prototype,r,s)}}static getPropertyDescriptor(r,e,n){let{get:s,set:o}=fn(this.prototype,r)??{get(){return this[e]},set(i){this[e]=i}};return{get:s,set(i){let d=s?.call(this);o?.call(this,i),this.requestUpdate(r,d,n)},configurable:!0,enumerable:!0}}static getPropertyOptions(r){return this.elementProperties.get(r)??Pt}static _$Ei(){if(this.hasOwnProperty(Ae("elementProperties")))return;let r=bn(this);r.finalize(),r.l!==void 0&&(this.l=[...r.l]),this.elementProperties=new Map(r.elementProperties)}static finalize(){if(this.hasOwnProperty(Ae("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(Ae("properties"))){let e=this.properties,n=[...gn(e),...vn(e)];for(let s of n)this.createProperty(s,e[s])}let r=this[Symbol.metadata];if(r!==null){let e=litPropertyMetadata.get(r);if(e!==void 0)for(let[n,s]of e)this.elementProperties.set(n,s)}this._$Eh=new Map;for(let[e,n]of this.elementProperties){let s=this._$Eu(e,n);s!==void 0&&this._$Eh.set(s,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(r){let e=[];if(Array.isArray(r)){let n=new Set(r.flat(1/0).reverse());for(let s of n)e.unshift(at(s))}else r!==void 0&&e.push(at(r));return e}static _$Eu(r,e){let n=e.attribute;return n===!1?void 0:typeof n=="string"?n:typeof r=="string"?r.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(r=>this.enableUpdating=r),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(r=>r(this))}addController(r){(this._$EO??=new Set).add(r),this.renderRoot!==void 0&&this.isConnected&&r.hostConnected?.()}removeController(r){this._$EO?.delete(r)}_$E_(){let r=new Map,e=this.constructor.elementProperties;for(let n of e.keys())this.hasOwnProperty(n)&&(r.set(n,this[n]),delete this[n]);r.size>0&&(this._$Ep=r)}createRenderRoot(){let r=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return Nt(r,this.constructor.elementStyles),r}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(r=>r.hostConnected?.())}enableUpdating(r){}disconnectedCallback(){this._$EO?.forEach(r=>r.hostDisconnected?.())}attributeChangedCallback(r,e,n){this._$AK(r,n)}_$ET(r,e){let n=this.constructor.elementProperties.get(r),s=this.constructor._$Eu(r,n);if(s!==void 0&&n.reflect===!0){let o=(n.converter?.toAttribute!==void 0?n.converter:Oe).toAttribute(e,n.type);this._$Em=r,o==null?this.removeAttribute(s):this.setAttribute(s,o),this._$Em=null}}_$AK(r,e){let n=this.constructor,s=n._$Eh.get(r);if(s!==void 0&&this._$Em!==s){let o=n.getPropertyOptions(s),i=typeof o.converter=="function"?{fromAttribute:o.converter}:o.converter?.fromAttribute!==void 0?o.converter:Oe;this._$Em=s;let d=i.fromAttribute(e,o.type);this[s]=d??this._$Ej?.get(s)??d,this._$Em=null}}requestUpdate(r,e,n,s=!1,o){if(r!==void 0){let i=this.constructor;if(s===!1&&(o=this[r]),n??=i.getPropertyOptions(r),!((n.hasChanged??Ue)(o,e)||n.useDefault&&n.reflect&&o===this._$Ej?.get(r)&&!this.hasAttribute(i._$Eu(r,n))))return;this.C(r,e,n)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(r,e,{useDefault:n,reflect:s,wrapped:o},i){n&&!(this._$Ej??=new Map).has(r)&&(this._$Ej.set(r,i??e??this[r]),o!==!0||i!==void 0)||(this._$AL.has(r)||(this.hasUpdated||n||(e=void 0),this._$AL.set(r,e)),s===!0&&this._$Em!==r&&(this._$Eq??=new Set).add(r))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let r=this.scheduleUpdate();return r!=null&&await r,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[s,o]of this._$Ep)this[s]=o;this._$Ep=void 0}let n=this.constructor.elementProperties;if(n.size>0)for(let[s,o]of n){let{wrapped:i}=o,d=this[s];i!==!0||this._$AL.has(s)||d===void 0||this.C(s,void 0,o,d)}}let r=!1,e=this._$AL;try{r=this.shouldUpdate(e),r?(this.willUpdate(e),this._$EO?.forEach(n=>n.hostUpdate?.()),this.update(e)):this._$EM()}catch(n){throw r=!1,this._$EM(),n}r&&this._$AE(e)}willUpdate(r){}_$AE(r){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(r)),this.updated(r)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(r){return!0}update(r){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(r){}firstUpdated(r){}};G.elementStyles=[],G.shadowRootOptions={mode:"open"},G[Ae("elementProperties")]=new Map,G[Ae("finalized")]=new Map,xn?.({ReactiveElement:G}),(Le.reactiveElementVersions??=[]).push("2.1.2");var ct=globalThis,Bt=t=>t,Fe=ct.trustedTypes,Mt=Fe?Fe.createPolicy("lit-html",{createHTML:t=>t}):void 0,dt="$lit$",Y=`lit$${Math.random().toFixed(9).slice(2)}$`,pt="?"+Y,wn=`<${pt}>`,pe=document,je=()=>pe.createComment(""),Ne=t=>t===null||typeof t!="object"&&typeof t!="function",ut=Array.isArray,Ht=t=>ut(t)||typeof t?.[Symbol.iterator]=="function",lt=`[ 	
\f\r]`,Ee=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,It=/-->/g,Lt=/>/g,ce=RegExp(`>|${lt}(?:([^\\s"'>=/]+)(${lt}*=${lt}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),Ut=/'/g,Ft=/"/g,Jt=/^(?:script|style|textarea|title)$/i,mt=t=>(r,...e)=>({_$litType$:t,strings:r,values:e}),a=mt(1),ht=mt(2),Ts=mt(3),B=Symbol.for("lit-noChange"),c=Symbol.for("lit-nothing"),qt=new WeakMap,de=pe.createTreeWalker(pe,129);function zt(t,r){if(!ut(t)||!t.hasOwnProperty("raw"))throw Error("invalid template strings array");return Mt!==void 0?Mt.createHTML(r):r}var Vt=(t,r)=>{let e=t.length-1,n=[],s,o=r===2?"<svg>":r===3?"<math>":"",i=Ee;for(let d=0;d<e;d++){let l=t[d],m,x,f=-1,h=0;for(;h<l.length&&(i.lastIndex=h,x=i.exec(l),x!==null);)h=i.lastIndex,i===Ee?x[1]==="!--"?i=It:x[1]!==void 0?i=Lt:x[2]!==void 0?(Jt.test(x[2])&&(s=RegExp("</"+x[2],"g")),i=ce):x[3]!==void 0&&(i=ce):i===ce?x[0]===">"?(i=s??Ee,f=-1):x[1]===void 0?f=-2:(f=i.lastIndex-x[2].length,m=x[1],i=x[3]===void 0?ce:x[3]==='"'?Ft:Ut):i===Ft||i===Ut?i=ce:i===It||i===Lt?i=Ee:(i=ce,s=void 0);let y=i===ce&&t[d+1].startsWith("/>")?" ":"";o+=i===Ee?l+wn:f>=0?(n.push(m),l.slice(0,f)+dt+l.slice(f)+Y+y):l+Y+(f===-2?d:y)}return[zt(t,o+(t[e]||"<?>")+(r===2?"</svg>":r===3?"</math>":"")),n]},De=class t{constructor({strings:r,_$litType$:e},n){let s;this.parts=[];let o=0,i=0,d=r.length-1,l=this.parts,[m,x]=Vt(r,e);if(this.el=t.createElement(m,n),de.currentNode=this.el.content,e===2||e===3){let f=this.el.content.firstChild;f.replaceWith(...f.childNodes)}for(;(s=de.nextNode())!==null&&l.length<d;){if(s.nodeType===1){if(s.hasAttributes())for(let f of s.getAttributeNames())if(f.endsWith(dt)){let h=x[i++],y=s.getAttribute(f).split(Y),$=/([.?@])?(.*)/.exec(h);l.push({type:1,index:o,name:$[2],strings:y,ctor:$[1]==="."?He:$[1]==="?"?Je:$[1]==="@"?ze:me}),s.removeAttribute(f)}else f.startsWith(Y)&&(l.push({type:6,index:o}),s.removeAttribute(f));if(Jt.test(s.tagName)){let f=s.textContent.split(Y),h=f.length-1;if(h>0){s.textContent=Fe?Fe.emptyScript:"";for(let y=0;y<h;y++)s.append(f[y],je()),de.nextNode(),l.push({type:2,index:++o});s.append(f[h],je())}}}else if(s.nodeType===8)if(s.data===pt)l.push({type:2,index:o});else{let f=-1;for(;(f=s.data.indexOf(Y,f+1))!==-1;)l.push({type:7,index:o}),f+=Y.length-1}o++}}static createElement(r,e){let n=pe.createElement("template");return n.innerHTML=r,n}};function ue(t,r,e=t,n){if(r===B)return r;let s=n!==void 0?e._$Co?.[n]:e._$Cl,o=Ne(r)?void 0:r._$litDirective$;return s?.constructor!==o&&(s?._$AO?.(!1),o===void 0?s=void 0:(s=new o(t),s._$AT(t,e,n)),n!==void 0?(e._$Co??=[])[n]=s:e._$Cl=s),s!==void 0&&(r=ue(t,s._$AS(t,r.values),s,n)),r}var qe=class{constructor(r,e){this._$AV=[],this._$AN=void 0,this._$AD=r,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(r){let{el:{content:e},parts:n}=this._$AD,s=(r?.creationScope??pe).importNode(e,!0);de.currentNode=s;let o=de.nextNode(),i=0,d=0,l=n[0];for(;l!==void 0;){if(i===l.index){let m;l.type===2?m=new be(o,o.nextSibling,this,r):l.type===1?m=new l.ctor(o,l.name,l.strings,this,r):l.type===6&&(m=new Ve(o,this,r)),this._$AV.push(m),l=n[++d]}i!==l?.index&&(o=de.nextNode(),i++)}return de.currentNode=pe,s}p(r){let e=0;for(let n of this._$AV)n!==void 0&&(n.strings!==void 0?(n._$AI(r,n,e),e+=n.strings.length-2):n._$AI(r[e])),e++}},be=class t{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(r,e,n,s){this.type=2,this._$AH=c,this._$AN=void 0,this._$AA=r,this._$AB=e,this._$AM=n,this.options=s,this._$Cv=s?.isConnected??!0}get parentNode(){let r=this._$AA.parentNode,e=this._$AM;return e!==void 0&&r?.nodeType===11&&(r=e.parentNode),r}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(r,e=this){r=ue(this,r,e),Ne(r)?r===c||r==null||r===""?(this._$AH!==c&&this._$AR(),this._$AH=c):r!==this._$AH&&r!==B&&this._(r):r._$litType$!==void 0?this.$(r):r.nodeType!==void 0?this.T(r):Ht(r)?this.k(r):this._(r)}O(r){return this._$AA.parentNode.insertBefore(r,this._$AB)}T(r){this._$AH!==r&&(this._$AR(),this._$AH=this.O(r))}_(r){this._$AH!==c&&Ne(this._$AH)?this._$AA.nextSibling.data=r:this.T(pe.createTextNode(r)),this._$AH=r}$(r){let{values:e,_$litType$:n}=r,s=typeof n=="number"?this._$AC(r):(n.el===void 0&&(n.el=De.createElement(zt(n.h,n.h[0]),this.options)),n);if(this._$AH?._$AD===s)this._$AH.p(e);else{let o=new qe(s,this),i=o.u(this.options);o.p(e),this.T(i),this._$AH=o}}_$AC(r){let e=qt.get(r.strings);return e===void 0&&qt.set(r.strings,e=new De(r)),e}k(r){ut(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,n,s=0;for(let o of r)s===e.length?e.push(n=new t(this.O(je()),this.O(je()),this,this.options)):n=e[s],n._$AI(o),s++;s<e.length&&(this._$AR(n&&n._$AB.nextSibling,s),e.length=s)}_$AR(r=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);r!==this._$AB;){let n=Bt(r).nextSibling;Bt(r).remove(),r=n}}setConnected(r){this._$AM===void 0&&(this._$Cv=r,this._$AP?.(r))}},me=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(r,e,n,s,o){this.type=1,this._$AH=c,this._$AN=void 0,this.element=r,this.name=e,this._$AM=s,this.options=o,n.length>2||n[0]!==""||n[1]!==""?(this._$AH=Array(n.length-1).fill(new String),this.strings=n):this._$AH=c}_$AI(r,e=this,n,s){let o=this.strings,i=!1;if(o===void 0)r=ue(this,r,e,0),i=!Ne(r)||r!==this._$AH&&r!==B,i&&(this._$AH=r);else{let d=r,l,m;for(r=o[0],l=0;l<o.length-1;l++)m=ue(this,d[n+l],e,l),m===B&&(m=this._$AH[l]),i||=!Ne(m)||m!==this._$AH[l],m===c?r=c:r!==c&&(r+=(m??"")+o[l+1]),this._$AH[l]=m}i&&!s&&this.j(r)}j(r){r===c?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,r??"")}},He=class extends me{constructor(){super(...arguments),this.type=3}j(r){this.element[this.name]=r===c?void 0:r}},Je=class extends me{constructor(){super(...arguments),this.type=4}j(r){this.element.toggleAttribute(this.name,!!r&&r!==c)}},ze=class extends me{constructor(r,e,n,s,o){super(r,e,n,s,o),this.type=5}_$AI(r,e=this){if((r=ue(this,r,e,0)??c)===B)return;let n=this._$AH,s=r===c&&n!==c||r.capture!==n.capture||r.once!==n.once||r.passive!==n.passive,o=r!==c&&(n===c||s);s&&this.element.removeEventListener(this.name,this,n),o&&this.element.addEventListener(this.name,this,r),this._$AH=r}handleEvent(r){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,r):this._$AH.handleEvent(r)}},Ve=class{constructor(r,e,n){this.element=r,this.type=6,this._$AN=void 0,this._$AM=e,this.options=n}get _$AU(){return this._$AM._$AU}_$AI(r){ue(this,r)}},Kt={M:dt,P:Y,A:pt,C:1,L:Vt,R:qe,D:Ht,V:ue,I:be,H:me,N:Je,U:ze,B:He,F:Ve},$n=ct.litHtmlPolyfillSupport;$n?.(De,be),(ct.litHtmlVersions??=[]).push("3.3.3");var Qt=(t,r,e)=>{let n=e?.renderBefore??r,s=n._$litPart$;if(s===void 0){let o=e?.renderBefore??null;n._$litPart$=s=new be(r.insertBefore(je(),o),o,void 0,e??{})}return s._$AI(t),s};var ft=globalThis,w=class extends G{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let r=super.createRenderRoot();return this.renderOptions.renderBefore??=r.firstChild,r}update(r){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(r),this._$Do=Qt(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return B}};w._$litElement$=!0,w.finalized=!0,ft.litElementHydrateSupport?.({LitElement:w});var _n=ft.litElementPolyfillSupport;_n?.({LitElement:w});(ft.litElementVersions??=[]).push("4.2.2");var C=t=>(r,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(t,r)}):customElements.define(t,r)};var kn={attribute:!0,type:String,converter:Oe,reflect:!1,hasChanged:Ue},Cn=(t=kn,r,e)=>{let{kind:n,metadata:s}=e,o=globalThis.litPropertyMetadata.get(s);if(o===void 0&&globalThis.litPropertyMetadata.set(s,o=new Map),n==="setter"&&((t=Object.create(t)).wrapped=!0),o.set(e.name,t),n==="accessor"){let{name:i}=e;return{set(d){let l=r.get.call(this);r.set.call(this,d),this.requestUpdate(i,l,t,!0,d)},init(d){return d!==void 0&&this.C(i,void 0,t,d),d}}}if(n==="setter"){let{name:i}=e;return function(d){let l=this[i];r.call(this,d),this.requestUpdate(i,l,t,!0,d)}}throw Error("Unsupported decorator location: "+n)};function v(t){return(r,e)=>typeof e=="object"?Cn(t,r,e):((n,s,o)=>{let i=s.hasOwnProperty(o);return s.constructor.createProperty(o,n),i?Object.getOwnPropertyDescriptor(s,o):void 0})(t,r,e)}function b(t){return v({...t,state:!0,attribute:!1})}var he=(t,r,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof r!="object"&&Object.defineProperty(t,r,e),e);function Wt(t,r){return(e,n,s)=>{let o=i=>i.renderRoot?.querySelector(t)??null;if(r){let{get:i,set:d}=typeof n=="object"?e:s??(()=>{let l=Symbol();return{get(){return this[l]},set(m){this[l]=m}}})();return he(e,n,{get(){let l=i.call(this);return l===void 0&&(l=o(this),(l!==null||this.hasUpdated)&&d.call(this,l)),l}})}return he(e,n,{get(){return o(this)}})}}var T=k`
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
`,te=k`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var fe=class extends w{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};fe.styles=[T,te,k`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],u([v()],fe.prototype,"text",2),u([v({type:Boolean,reflect:!0,attribute:"on-sidebar"})],fe.prototype,"onSidebar",2),fe=u([C("erpl-section-label")],fe);var re=class extends Event{constructor(r,e,n,s){super("context-request",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e,this.callback=n,this.subscribe=s??!1}};var ye=class{constructor(r,e,n,s){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(o,i)=>{this.unsubscribe&&(this.unsubscribe!==i&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=o,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(o,i)),this.unsubscribe=i},this.host=r,e.context!==void 0){let o=e;this.context=o.context,this.callback=o.callback,this.subscribe=o.subscribe??!1}else this.context=e,this.callback=n,this.subscribe=s??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new re(this.context,this.host,this.t,this.subscribe))}};var Ke=class{get value(){return this.o}set value(r){this.setValue(r)}setValue(r,e=!1){let n=e||!Object.is(r,this.o);this.o=r,n&&this.updateObservers()}constructor(r){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:n}]of this.subscriptions)e(this.o,n)},r!==void 0&&(this.value=r)}addCallback(r,e,n){if(!n)return void r(this.value);this.subscriptions.has(r)||this.subscriptions.set(r,{disposer:()=>{this.subscriptions.delete(r)},consumerHost:e});let{disposer:s}=this.subscriptions.get(r);r(this.value,s)}clearCallbacks(){this.subscriptions.clear()}};var gt=class extends Event{constructor(r,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e}},xe=class extends Ke{constructor(r,e,n){super(e.context!==void 0?e.initialValue:n),this.onContextRequest=s=>{if(s.context!==this.context)return;let o=s.contextTarget??s.composedPath()[0];o!==this.host&&(s.stopPropagation(),this.addCallback(s.callback,o,s.subscribe))},this.onProviderRequest=s=>{if(s.context!==this.context||(s.contextTarget??s.composedPath()[0])===this.host)return;let o=new Set;for(let[i,{consumerHost:d}]of this.subscriptions)o.has(i)||(o.add(i),d.dispatchEvent(new re(this.context,d,i,!0)));s.stopPropagation()},this.host=r,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new gt(this.context,this.host))}};function vt({context:t}){return(r,e)=>{let n=new WeakMap;if(typeof e=="object")return{get(){return r.get.call(this)},set(s){return n.get(this).setValue(s),r.set.call(this,s)},init(s){return n.set(this,new xe(this,{context:t,initialValue:s})),s}};{r.constructor.addInitializer((i=>{n.set(i,new xe(i,{context:t}))}));let s=Object.getOwnPropertyDescriptor(r,e),o;if(s===void 0){let i=new WeakMap;o={get(){return i.get(this)},set(d){n.get(this).setValue(d),i.set(this,d)},configurable:!0,enumerable:!0}}else{let i=s.set;o={...s,set(d){n.get(this).setValue(d),i?.call(this,d)}}}return void Object.defineProperty(r,e,o)}}}function j({context:t,subscribe:r}){return(e,n)=>{typeof n=="object"?n.addInitializer((function(){new ye(this,{context:t,callback:s=>{e.set.call(this,s)},subscribe:r})})):e.constructor.addInitializer((s=>{new ye(s,{context:t,callback:o=>{s[n]=o},subscribe:r})}))}}var ne=["used-by","depends-on","downstream","drivers"],bt={name:"discover"};function Rn(t){let[r="",e=""]=t.split("?",2),n=new URLSearchParams(e),s;try{s=r.split("/").filter(Boolean).map(decodeURIComponent)}catch{return bt}let[o,i,d]=s;if(s.length===0){let l=n.get("domain");return l?{name:"discover",domain:l}:bt}if(o==="admin"&&s.length===2&&(i==="sync"||i==="feed"))return{name:i};if(o==="curate"&&i&&s.length===2)return{name:"curate",id:i};if(o==="entity"&&i&&s.length===2)return{name:"entity",id:i};if(o==="entity"&&i&&s.length===3&&d==="relate"){let l=ne.find(m=>m===n.get("lens"));return l?{name:"relate",id:i,lens:l}:{name:"relate",id:i}}return bt}function M(t){switch(t.name){case"discover":return t.domain?`/?${new URLSearchParams({domain:t.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(t.id)}`;case"relate":return`/entity/${encodeURIComponent(t.id)}/relate${t.lens?`?lens=${t.lens}`:""}`;case"curate":return`/curate/${encodeURIComponent(t.id)}`;case"sync":return"/admin/sync";case"feed":return"/admin/feed"}}var Qe=class{constructor(r=window){this.win=r;this.listeners=new Set;this.onPopState=()=>this.show(this.address());this.current=this.address(),r.addEventListener("popstate",this.onPopState)}get route(){return this.current}navigate(r,{replace:e=!1}={}){this.win.history[e?"replaceState":"pushState"](null,"",M(r)),this.show(r)}subscribe(r){return this.listeners.add(r),()=>this.listeners.delete(r)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return Rn(this.win.location.pathname+this.win.location.search)}show(r){this.current=r;for(let e of this.listeners)e(r)}};var yt="erpl-navigate";function V(t,r){t.dispatchEvent(new CustomEvent(yt,{detail:{route:r},bubbles:!0,composed:!0}))}function I(t,r,e){r.button!==0||r.metaKey||r.ctrlKey||r.shiftKey||r.altKey||(r.preventDefault(),V(t,e))}var E=Symbol.for("erpl-adt-transport");var Sn=["ABAP","DDIC","CDS","BW"],An=t=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${ht`<path d=${t} />`}</svg>`,xt={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},K=class extends w{constructor(){super(...arguments);this.route={name:"discover"};this.failure=""}updated(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.stats=void 0,this.types=void 0,this.failure="",!!e)try{let[n,s]=await Promise.all([e.stats(),e.objectTypes()]);if(e!==this.transport)return;this.stats=n,this.types=s}catch(n){if(e!==this.transport)return;this.failure=n instanceof Error?n.message:String(n)}}render(){let{route:e,stats:n}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${ht`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:xt.discover,current:e.name==="entity"||e.name==="discover"&&!e.domain,count:n?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:xt.sync,current:e.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:xt.feed,current:e.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${Sn.map(s=>{let o=this.count(s);return this.link({name:"discover",domain:s},s,{current:e.name==="discover"&&e.domain===s,count:o,empty:o===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(n=>n.domain===e).reduce((n,s)=>n+s.count,0)}link(e,n,s){return a`<a
      href=${M(e)}
      class=${s.empty?"empty":""}
      aria-current=${s.current?"page":c}
      @click=${o=>I(this,o,e)}
    >
      ${s.icon?An(s.icon):c}
      <span class="label">${n}</span>
      ${s.count===void 0?c:a`<span class="count">${s.count}</span>`}
      ${s.extra??c}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return c;let n=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${n} title=${n}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return c;let{schemaVersion:e,cacheSyncedAt:n}=this.stats,s=[e?`schema v${e}`:"",n?`synced ${n.slice(11,16)}`:""].filter(Boolean);return s.length===0?c:a`<footer title=${n??c}>${s.join(" · ")}</footer>`}};K.styles=[T,k`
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
    `],u([j({context:E,subscribe:!0}),v({attribute:!1})],K.prototype,"transport",2),u([v({attribute:!1})],K.prototype,"route",2),u([b()],K.prototype,"stats",2),u([b()],K.prototype,"types",2),u([b()],K.prototype,"failure",2),K=u([C("erpl-sidebar")],K);var X={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},we=t=>(...r)=>({_$litDirective$:t,values:r}),se=class{constructor(r){}get _$AU(){return this._$AM._$AU}_$AT(r,e,n){this._$Ct=r,this._$AM=e,this._$Ci=n}_$AS(r,e){return this.update(r,e)}update(r,e){return this.render(...e)}};var{I:On}=Kt,Gt=t=>t;var Xt=t=>t.strings===void 0,Yt=()=>document.createComment(""),$e=(t,r,e)=>{let n=t._$AA.parentNode,s=r===void 0?t._$AB:r._$AA;if(e===void 0){let o=n.insertBefore(Yt(),s),i=n.insertBefore(Yt(),s);e=new On(o,i,t,t.options)}else{let o=e._$AB.nextSibling,i=e._$AM,d=i!==t;if(d){let l;e._$AQ?.(t),e._$AM=t,e._$AP!==void 0&&(l=t._$AU)!==i._$AU&&e._$AP(l)}if(o!==s||d){let l=e._$AA;for(;l!==o;){let m=Gt(l).nextSibling;Gt(n).insertBefore(l,s),l=m}}}return e},oe=(t,r,e=t)=>(t._$AI(r,e),t),En={},_e=(t,r=En)=>t._$AH=r,Zt=t=>t._$AH,We=t=>{t._$AR(),t._$AA.remove()};var wt=we(class extends se{constructor(t){if(super(t),t.type!==X.PROPERTY&&t.type!==X.ATTRIBUTE&&t.type!==X.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!Xt(t))throw Error("`live` bindings can only contain a single expression")}render(t){return t}update(t,[r]){if(r===B||r===c)return r;let e=t.element,n=t.name;if(t.type===X.PROPERTY){if(r===e[n])return B}else if(t.type===X.BOOLEAN_ATTRIBUTE){if(!!r===e.hasAttribute(n))return B}else if(t.type===X.ATTRIBUTE&&e.getAttribute(n)===r+"")return B;return _e(t),r}});var ie=class extends w{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:c}
      </div>
      <slot name="actions"></slot>
    </div>`}};ie.styles=[T,k`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],u([v()],ie.prototype,"title",2),u([v()],ie.prototype,"subtitle",2),u([v({type:Boolean,reflect:!0})],ie.prototype,"entity",2),ie=u([C("erpl-page-header")],ie);var ke=class extends w{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};ke.styles=[T,k`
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
    `],u([v({reflect:!0})],ke.prototype,"kind",2),ke=u([C("erpl-pill")],ke);var $t=["Public","Internal","Confidential"],jn=["definition","owner","lob","confidentiality"],Nn=t=>$t.find(r=>r.toLowerCase()===t.toLowerCase())??t,Dn=t=>({definition:t.bizDefinition??"",owner:t.bizOwner??"",lob:t.bizLob??"",confidentiality:Nn(t.bizConfidentiality??"")}),er=t=>t instanceof Error?t.message:String(t),U=class extends w{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error=""}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:n}=this;if(this.entity=void 0,this.saving=!1,this.error="",!e||!n)return;let s=()=>e===this.transport&&n===this.entityId;try{let o=await e.getEntity(n);if(!s())return;o&&(this.initial=this.draft=Dn(o)),this.entity=o}catch(o){s()&&(this.error=er(o))}}changes(){let e={};for(let n of jn){let s=this.draft[n].trim();s!==this.initial[n].trim()&&(e[n]=s)}return e}back(){V(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:n,entityId:s}=this,o=this.changes();if(!(!n||this.saving||Object.keys(o).length===0)){this.saving=!0,this.error="";try{await n.annotate(s,o),s===this.entityId&&this.back()}catch(i){s===this.entityId&&(this.error=`Save failed: ${er(i)}`)}finally{s===this.entityId&&(this.saving=!1)}}}edit(e){return n=>{this.draft={...this.draft,[e]:n.target.value}}}line(e,n){return a`<div>
      <label for=${e}>${n}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${wt(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,n=["",...$t,...e&&!$t.includes(e)?[e]:[]];return a`<div>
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
            .value=${wt(this.draft.definition)}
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
    </form>`}render(){let{entity:e}=this,n=e?[e.domain,e.objectType,e.technicalName].join(" · "):"";return a`
      ${e?a`<erpl-page-header entity title=${e.displayName||e.technicalName} subtitle=${n}>
            </erpl-page-header>
            ${this.renderForm()}`:c}
      ${e===null?a`<p class="muted">Entity not found</p>`:c}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${this.transport&&this.entityId&&e===void 0&&!this.error?a`<p class="meta">Loading…</p>`:c}
    `}};U.styles=[T,k`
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
    `],u([v({attribute:"entity-id"})],U.prototype,"entityId",2),u([j({context:E,subscribe:!0}),v({attribute:!1})],U.prototype,"transport",2),u([b()],U.prototype,"entity",2),u([b()],U.prototype,"initial",2),u([b()],U.prototype,"draft",2),u([b()],U.prototype,"saving",2),u([b()],U.prototype,"error",2),U=u([C("erpl-curate")],U);var Ge=we(class extends se{constructor(){super(...arguments),this.key=c}render(t,r){return this.key=t,r}update(t,[r,e]){return r!==this.key&&(_e(t),this.key=r),e}});var tr=(t,r,e)=>{let n=new Map;for(let s=r;s<=e;s++)n.set(t[s],s);return n},rr=we(class extends se{constructor(t){if(super(t),t.type!==X.CHILD)throw Error("repeat() can only be used in text expressions")}dt(t,r,e){let n;e===void 0?e=r:r!==void 0&&(n=r);let s=[],o=[],i=0;for(let d of t)s[i]=n?n(d,i):i,o[i]=e(d,i),i++;return{values:o,keys:s}}render(t,r,e){return this.dt(t,r,e).values}update(t,[r,e,n]){let s=Zt(t),{values:o,keys:i}=this.dt(r,e,n);if(!Array.isArray(s))return this.ut=i,o;let d=this.ut??=[],l=[],m,x,f=0,h=s.length-1,y=0,$=o.length-1;for(;f<=h&&y<=$;)if(s[f]===null)f++;else if(s[h]===null)h--;else if(d[f]===i[y])l[y]=oe(s[f],o[y]),f++,y++;else if(d[h]===i[$])l[$]=oe(s[h],o[$]),h--,$--;else if(d[f]===i[$])l[$]=oe(s[f],o[$]),$e(t,l[$+1],s[f]),f++,$--;else if(d[h]===i[y])l[y]=oe(s[h],o[y]),$e(t,s[f],s[h]),h--,y++;else if(m===void 0&&(m=tr(i,y,$),x=tr(d,f,h)),m.has(d[f]))if(m.has(d[h])){let O=x.get(i[y]),H=O!==void 0?s[O]:null;if(H===null){let ee=$e(t,s[f]);oe(ee,o[y]),l[y]=ee}else l[y]=oe(H,o[y]),$e(t,s[f],H),s[O]=null;y++}else We(s[h]),h--;else We(s[f]),f++;for(;y<=$;){let O=$e(t,l[$+1]);oe(O,o[y]),l[y++]=O}for(;f<=h;){let O=s[f++];O!==null&&We(O)}return this.ut=i,_e(t,l),B}});var Q=class extends w{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let n=new Set(this.open);n.delete(e)||n.add(e),this.open=n}cells(e,n=""){return e.map((s,o)=>a`<div class="cell ${n}" style="flex-grow:${this.columns?.[o]??1}">${s}</div>`)}renderRow(e,n,s){let o=e.detail!==void 0&&e.detail!==null,i=o&&this.open.has(n),d=o?()=>this.toggle(n):e.onClick,l=m=>{m.target!==m.currentTarget||m.key!=="Enter"&&m.key!==" "||(m.preventDefault(),d?.())};return a`<div class="item">
      <div
        class="line row"
        role=${d?"button":c}
        tabindex=${d?"0":c}
        aria-expanded=${o?String(i):c}
        @click=${d??c}
        @keydown=${d?l:c}
      >
        ${s?a`<span class="chevron" aria-hidden="true">${o?i?"▾":"▸":""}</span>`:c}
        ${this.cells(e.cells)}
      </div>
      ${i?a`<div class="detail">${e.detail}</div>`:c}
    </div>`}render(){let e=this.rows.some(n=>n.detail!==void 0&&n.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${e?a`<span class="chevron"></span>`:c}
            ${this.cells(this.header.map(n=>n.toUpperCase()),"caps")}
          </div>`:c}
      ${rr(this.rows,(n,s)=>n.id??`#${s}`,(n,s)=>this.renderRow(n,n.id??`#${s}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:c}
    `}};Q.styles=[T,te,k`
      .line { display: flex; align-items: center; gap: var(--space-sm); min-height: 30px; padding: 5px 0; }
      .cell { flex-basis: 0; min-width: 0; overflow-wrap: anywhere; }
      .chevron { width: 12px; flex: none; color: var(--ink-subtle); }
      .head { border-bottom: 1px solid var(--line); }
      .item + .item { border-top: 1px solid var(--line); }
      .row[tabindex] { cursor: pointer; }
      .row[tabindex]:hover { background: var(--inset-bg); }
      .detail { background: var(--inset-bg); padding: var(--space-xs) var(--space-sm) var(--space-xs) 24px; }
      .empty { padding: var(--space-xs) 0; color: var(--ink-subtle); }
    `],u([v({attribute:!1})],Q.prototype,"header",2),u([v({attribute:!1})],Q.prototype,"rows",2),u([v({attribute:!1})],Q.prototype,"columns",2),u([v({attribute:"empty-text"})],Q.prototype,"emptyText",2),u([b()],Q.prototype,"open",2),Q=u([C("erpl-divided-table")],Q);var Ce=class extends w{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(e=>a`<dt class="muted">${e.label}</dt><dd class=${e.mono?"mono":""}>${e.value??""}</dd>`)}
    </dl>`}};Ce.styles=[T,k`
      dl { display: grid; grid-template-columns: var(--kv-key-width, 160px) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
    `],u([v({attribute:!1})],Ce.prototype,"entries",2),Ce=u([C("erpl-kv-table")],Ce);var ge=t=>t.filter(r=>r.value!==null&&r.value!==void 0&&r.value!=="");function Ye(t,r){return t===null?null:t?r?`Yes (${r})`:"Yes":"No"}function _t(t){return t.constant!==null?`constant '${t.constant}'`:t.source??(t.isNull?"null":"")}function nr(t){let r=Array.from({length:Math.max(t.leftFields.length,t.rightFields.length)},(n,s)=>`${t.leftFields[s]??"?"} = ${t.rightFields[s]??"?"}`).join(", "),e=Object.entries(t.properties).map(([n,s])=>`${n} ${s}`);return[r,...e].filter(Boolean).join(" · ")}function Te(t,r){return t?r?a`${t} (${r})`:t:null}function sr(t,r){return[t.formula,t.constant!==null?`constant '${t.constant}'`:null,t.lookupObject!==null?a`${["lookup",t.lookupType].filter(Boolean).join(" ")} ${r(t.lookupObject)}`:null,[t.routineClass,t.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((n,s)=>a`${s?" · ":""}${n}`)}function or(t){return[t.kind,[t.className,t.method].filter(Boolean).join("=>"),t.field].filter(Boolean).join(" · ")}function ir(t,{block:r,name:e}){let n=ge([{label:"Type",value:t.type},{label:"Source",value:Te(e(t.sourceName),t.sourceType),mono:!0},{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Target",value:Te(e(t.targetName),t.targetType),mono:!0},{label:"Update mode",value:t.updateMode},{label:"Semantic group",value:t.semanticGroup.join(", "),mono:!0},{label:"Filter routine",value:t.filterRoutine,mono:!0},...t.settings.map(([o,i])=>({label:o,value:i,mono:!0})),{label:"Program flow",value:t.flow.join(" → ")}]),s=t.filters.map((o,i)=>({id:`filter-${i}`,cells:[a`<span class="mono">${o.field}</span>`,a`<span class="mono">${o.condition}</span>`,o.selected?"Yes":""],detail:o.routine?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.routine}</pre>`:void 0}));return[r("dtp","Data transfer process",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`),s.length?r("dtp-filters","Filters",a`<erpl-divided-table
          .header=${["Field","Selection","Selected"]}
          .columns=${[2,4,1]}
          .rows=${s}
        ></erpl-divided-table>`):c]}function ar(t,{block:r}){let e=ge([{label:"Source system",value:t.sourceSystem,mono:!0},{label:"Type",value:t.type},{label:"Delta process",value:t.deltaProcess,mono:!0},{label:"Application component",value:t.applicationComponent,mono:!0},{label:"Adapter",value:t.adapter,mono:!0},...t.delta.map(([o,i])=>({label:o,value:i,mono:!0}))]),n=t.segments.map(o=>({id:o.id,cells:[a`<span class="mono">${o.id}</span>`,o.description,[o.psaVersion&&`PSA version ${o.psaVersion}`,(o.dateFrom||o.dateTo)&&`valid ${o.dateFrom??""} – ${o.dateTo??""}`,o.language&&`language ${o.language}`].filter(Boolean).join(" · ")]})),s=t.fields.map(o=>({id:o.name,cells:[a`<span class="mono">${o.name}</span>`,o.dataType,a`<span class="mono">${o.conversion}</span>`,o.transfer===null?"":o.transfer?"Yes":"No"]}));return[r("rsds","DataSource",a`<erpl-kv-table .entries=${e}></erpl-kv-table>`),n.length?r("segments","Segments",a`<erpl-divided-table
          .header=${["Segment","Description","Technical"]}
          .columns=${[1,2,4]}
          .rows=${n}
        ></erpl-divided-table>`):c,s.length?r("rsds-fields","Transfer and conversion",a`<erpl-divided-table
          .header=${["Field","Type","Conversion","Transfer"]}
          .columns=${[3,1,1,1]}
          .rows=${s}
        ></erpl-divided-table>`):c]}var Pn={rows:"Rows",columns:"Columns",free:"Free"},Bn={CharacteristicValue:"characteristic value",HierarchyNodes:"hierarchy nodes",Hierarchy:"hierarchy",Formula:"formula",Text:"text",SingleValue:"single value",SeveralSingleValues:"several single values",Interval:"interval",SelectionOption:"selection option",Optional:"optional",Mandatory:"mandatory",MandatoryWithInitial:"mandatory, initial allowed",UserEntry:"manual entry",SAPExit:"SAP exit",CustomerExit:"customer exit",ReplacementPath:"replacement path",Authorization:"authorization"},lr=(...t)=>t.filter(Boolean).map(r=>Bn[r]??r).join(" · "),ve=t=>a`<span class="mono">${t}</span>`,Mn=(t,{name:r})=>({id:t.name,cells:[a`<div class="mono">${t.name}</div>${t.description?a`<div class="meta">${t.description}</div>`:c}`,ve(r(t.infoObject)),lr(t.type,t.represents),lr(t.inputType,t.processing),ve(t.defaults.join(", "))]});function cr(t,r){let{block:e,name:n}=r,s=(o,i,d,l,m)=>m.length?e(o,i,a`<erpl-divided-table
          .header=${d}
          .columns=${l}
          .rows=${m}
        ></erpl-divided-table>`):c;return[e("query","Query",a`<erpl-kv-table
      .entries=${t.infoProvider?[{label:"Provider",value:n(t.infoProvider),mono:!0}]:[]}
    ></erpl-kv-table>`),s("axes","Rows, columns, free characteristics",["Axis","Characteristic","Description"],[1,3,4],t.characteristics.map(o=>({id:`${o.axis}/${o.name}`,cells:[Pn[o.axis],ve(o.structure?o.name:n(o.name)),o.title]}))),s("filters","Filters and default values",["Characteristic","Selection","Kind"],[2,5,1],t.filters.map((o,i)=>({id:`${i}/${o.name}`,cells:[ve(n(o.name)),ve(o.condition),o.kind]}))),s("variables","Variables",["Variable","InfoObject","Type","Entry","Default"],[6,5,5,5,3],t.variables.map(o=>Mn(o,r))),s("keyfigures","Key figures",["Key figure","Kind","Definition"],[6,3,10],t.keyFigures.map((o,i)=>({id:`${i}/${o.name}`,cells:[o.name,o.kind,ve(o.exception&&!o.definition?.includes("[exception")?`${o.definition??""} [exception: ${o.exception}]`:o.definition)]}))),s("conditions","Conditions and exceptions",["Name","Kind","Rule"],[3,2,4],t.conditions.map((o,i)=>({id:`${i}/${o.name}`,cells:[o.name,o.active?o.kind:`${o.kind} (inactive)`,ve(o.rules.join("; "))]})))]}var Xe=()=>({refs:new Map,inputs:new Map});var In=new Set(["lineage","xref","elem-provider"]);async function dr(t){let r=await t(),e=[...r.edges];for(;r.nextCursor!==null;)r=await t(r.nextCursor),e.push(...r.edges);return e}async function pr(t,r){let e=Xe(),{id:n,bw:s}=r,o=s&&(s.query||s.trfn||s.dtp);if(!s||!(s.infoObject||s.hcpr||o))return e;let i=async()=>{let l=await dr(m=>t.edgesFrom(n,{maxResults:500,cursor:m}));for(let m of l)m.resolution==="resolved"&&m.toTechnicalName&&e.refs.set(m.toTechnicalName,m.toId)},d=async()=>{let l=await dr(m=>t.whereUsed(n,{maxResults:500,cursor:m}));for(let m of l)m.fromTechnicalName&&(m.kind==="hcpr_input"?e.inputs.set(m.fromTechnicalName,m.fromId):o&&In.has(m.kind)&&e.refs.set(m.fromTechnicalName,m.fromId))};return await Promise.allSettled([i(),s.hcpr||o?d():Promise.resolve()]),e}var Ln=200,Un={NAV:"navigation",DIS:"display"},W=class extends w{constructor(){super(...arguments);this.references=Xe();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:n}=this;if(this.references=Xe(),!e||!n)return;let s=await pr(n,e);e===this.entity&&n===this.transport&&(this.references=s)}name(e,n=this.references.refs){if(!e)return e;let s=n.get(e);if(!s)return e;let o={name:"entity",id:s};return a`<a href=${M(o)} @click=${i=>I(this,i,o)}>${e}</a>`}block(e,n,s){return a`<section data-block=${e}>
      <erpl-section-label .text=${n}></erpl-section-label>
      ${s}
    </section>`}unread(e){if(e.schemaComplete)return c;let n=Math.max(e.unknownPartsTotal,e.unknownParts.length),s=n?`${n} ${n===1?"part":"parts"} not read`:"Some parts not read",o=n-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${s} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul class="mono">${e.unknownParts.map(i=>a`<li>${i}</li>`)}</ul>
            ${o>0?a`<p class="meta">… and ${o} more</p>`:c}`:c}
    </div>`}infoObject(e){let n=e.stockCoverage,s=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),o=(m,x)=>({label:m,value:x&&this.name(x),mono:!0}),i=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:o("Reference characteristic",e.exceptionRefIobj),d=ge([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},i,o("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},o("Inflow",e.inflowIobj),o("Outflow",e.outflowIobj),o("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:n?.periods},{label:"Stock coverage calculation",value:n?.calculationType},o("Stock key figure",n?.stockKeyfigure??null),o("Demand key figure",n?.demandKeyfigure??null),{label:"Time granularity",value:n?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((m,x)=>a`${x?", ":""}${this.name(m)}`):null,mono:!0},{label:"Master data",value:Ye(e.hasMasterData)},{label:"Texts",value:Ye(e.hasTexts,s)},{label:"Hierarchies",value:Ye(e.hasHierarchies,e.hierarchyTimeDependency)}]),l=e.attributes.map(m=>({id:m.name,cells:[a`<span class="mono">${this.name(m.name)}</span>`,[m.type&&(Un[m.type]??m.type),m.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${m.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${d}></erpl-kv-table>`)}
      ${l.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${l}
          ></erpl-divided-table>`):c}
    `}nodes(e){let n=[...e.nodes];for(let{node:s}of e.inputs)n.some(o=>o.name===s)||n.push({name:s,type:null,isDefault:!1,joins:[]});return n.map(s=>{let o=e.inputs.filter(i=>i.node===s.name).map(i=>({id:i.input,cells:[a`<span class="mono">${this.name(i.provider??i.input,this.references.inputs)}</span>`,i.providerType,a`<span class="mono">${i.alias}</span>`,String(e.mappings.filter(d=>d.node===s.name&&d.input===i.input).length)]}));return this.block(`node-${s.name}`,`${s.type??"node"} ${s.name}`,a`
        ${s.joins.map(i=>a`<p class="join mono">Join: ${nr(i)}</p>`)}
        ${o.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${o}
            ></erpl-divided-table>`:c}
      `)})}mappings(e){if(!e.mappings.length)return c;let n=this.filter.trim().toLowerCase(),s=n?e.mappings.filter(l=>[l.target,_t(l),l.input,l.node].some(m=>m.toLowerCase().includes(n))):e.mappings,o=new Set(e.mappings.map(l=>l.node)).size>1,i=s.slice(0,Ln).map(l=>({id:`${l.node}/${l.input}/${l.target}`,cells:[a`<span class="mono">${this.name(l.target)}</span>`,a`<span class="mono">← ${_t(l)}</span>`,a`<span class="mono muted">${l.input}</span>`,...o?[a`<span class="mono muted">${l.node}</span>`]:[]]})),d=s.length-i.length;return this.block("mappings","Mappings",a`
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
      ${d>0?a`<p class="meta">${d} more — narrow the filter.</p>`:c}
    `)}transformation(e){let n=ge([{label:"Source",value:Te(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:Te(this.name(e.targetName),e.targetType),mono:!0}]),s=e.rules.map((i,d)=>({id:`rule-${d}`,cells:[a`<span class="mono">${i.targetFields.join(", ")}</span>`,a`<span class="mono">${i.sourceFields.join(", ")}</span>`,i.kind??i.ruleType,a`<span class="mono">${sr(i,l=>this.name(l))}</span>`]})),o=e.routines.map((i,d)=>({id:`routine-${d}`,cells:[a`<span class="mono">${or(i)}</span>`],detail:i.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${i.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`)}
      ${s.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${s}
          ></erpl-divided-table>`):c}
      ${o.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${o}></erpl-divided-table>`):c}
    `}other(e){if(e.infoObject||e.adso||e.hcpr||e.trfn||e.query||e.dtp||e.rsds)return c;let n=Object.keys(e.raw).filter(s=>s!=="schema_complete"&&!s.startsWith("unknown_parts"));return n.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${n.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):c}render(){let e=this.entity?.bw;if(!e)return c;let n=e.adso?ge([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[],s={block:(o,i,d)=>this.block(o,i,d),name:o=>this.name(o)};return a`
      ${this.unread(e)}
      ${e.query?cr(e.query,s):c}
      ${e.dtp?ir(e.dtp,s):c}
      ${e.rsds?ar(e.rsds,s):c}
      ${e.infoObject?this.infoObject(e.infoObject):c}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`):c}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:c}
      ${e.trfn?this.transformation(e.trfn):c}
      ${this.other(e)}
    `}};W.styles=[T,k`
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
    `],u([v({attribute:!1})],W.prototype,"entity",2),u([j({context:E,subscribe:!0}),v({attribute:!1})],W.prototype,"transport",2),u([b()],W.prototype,"references",2),u([b()],W.prototype,"filter",2),u([b()],W.prototype,"showUnread",2),W=u([C("erpl-bw-section")],W);var D=t=>typeof t=="object"&&t!==null&&!Array.isArray(t),R=t=>D(t)?t:null,_=t=>Array.isArray(t)?t.filter(D):[],g=t=>typeof t=="string"?t:null;function p(t){return typeof t=="string"?t===""?null:t:typeof t=="number"||typeof t=="boolean"?String(t):null}var J=t=>Array.isArray(t)?t.map(p).filter(r=>r!==null):[],S=t=>typeof t=="number"?Math.trunc(t):null,A=t=>typeof t=="boolean"?t:null;function Ze(t,r){let e=s=>Date.UTC(s.getFullYear(),s.getMonth(),s.getDate()),n=Math.round((e(r)-e(t))/864e5);return n===0?"today":n===1?"yesterday":n>1&&n<=7?`${n} days ago`:new Date(e(t)).toISOString().slice(0,10)}function ur(t){return["changed","added","removed","unchanged"].filter(e=>(t[e]??0)>0).map(e=>`${t[e]} ${e}`).join(" · ")||"No changes"}var Fn={uses:"uses",uses_iobj:"uses",unit_of:"Unit",exception_ref:"Exception aggregation reference",hcpr_input:"Input",reference:"Reference characteristic",noncumulative_flow:"Non-cumulative flow",trfn_lookup:"Lookup",lineage:"Data flow",xref:"Cross-reference","elem-provider":"Query provider",fk:"Foreign key"};function et(t){let r=t.replace(/[_-]+/g," ");return Fn[t]??r.charAt(0).toUpperCase()+r.slice(1)}var qn=7;function hr(t){if(!t)return null;let r=new Date(t.replace(" ","T"));return Number.isNaN(r.getTime())?null:r}function fr(t,r){let e=hr(t.extractedAt);return[t.domain,t.objectType,t.technicalName,e&&`extracted ${Ze(e,r)}`].filter(Boolean).join(" · ")}function gr(t,r){if(t.bw&&(!t.bw.schemaComplete||t.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(t.isCurated)return{kind:"success",label:"Curated"};let e=hr(t.extractedAt),n=s=>Date.UTC(s.getFullYear(),s.getMonth(),s.getDate());return e&&(n(r)-n(e))/864e5>qn?{kind:"neutral",label:"Stale"}:null}var Hn=["Public","Internal","Confidential"];function Jn(t){return Hn.find(e=>e.toLowerCase()===t?.toLowerCase())??t}var vr=t=>t.filter(r=>!!r.value);function br(t){return vr([{label:"Definition",value:t.bizDefinition},{label:"Owner",value:t.bizOwner},{label:"Line of business",value:t.bizLob},{label:"Confidentiality",value:Jn(t.bizConfidentiality)},{label:"Curated by",value:t.bizCuratedBy},{label:"Curated at",value:t.bizCuratedAt?.slice(0,16)}])}function yr(t){if(!t.dataType)return"";let r=t.notes?.precision,e=t.length??(typeof r=="number"?r:null);return e===null?t.dataType:`${t.dataType}(${t.decimals?`${e},${t.decimals}`:e})`}function zn(t){return D(t)?[[t.low,t.high].filter(e=>e!==void 0&&e!=="").join(" – "),t.text].filter(Boolean).join(" "):String(t)}var Vn=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function Kn(t){return t.annotations?t.annotations.map(String):Object.entries(t.notes??{}).filter(([r,e])=>!Vn.has(r)&&!(r==="info_object"&&e===t.name)).map(([r,e])=>`${r}: ${typeof e=="object"?JSON.stringify(e):e}`)}var mr=t=>t.length?a`${t.map(r=>a`<div>${r}</div>`)}`:null;function xr(t){return vr([{label:"Check table",value:t.checkTable,mono:!0},{label:"Fixed values",value:mr((t.fixedValues??[]).map(zn))},{label:"Aggregation",value:t.aggregation},{label:"Unit",value:t.unit,mono:!0},{label:"Exception aggregation",value:t.exceptionAggregation},{label:"Non-cumulative",value:t.nonCumulative?"Yes":null},{label:"Formula",value:t.formula,mono:!0},{label:"Source expression",value:t.sourceExpression,mono:!0},{label:"Annotations",value:mr(Kn(t)),mono:!0}])}var F=class extends w{constructor(){super(...arguments);this.entityId="";this.readOnly=!1;this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let n=this.renderRoot.querySelector(".more");n&&!e.composedPath().includes(n)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let n=await this.transport.getEntity(this.entityId);e===this.request&&(this.entity=n)}catch(n){e===this.request&&(this.failure=n instanceof Error?n.message:String(n))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,n){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,V(this,n)}}>${e}</button>`}link(e,n,s=""){return a`<a class=${s} href=${M(e)}
      @click=${o=>I(this,o,e)}>${n}</a>`}renderHeader(e,n){let s=gr(e,n);return a`<header>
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
      <div class="subtitle mono">${fr(e,n)}</div>
    </header>`}renderContext(e){let n=br(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${n.length?a`<erpl-kv-table .entries=${n}></erpl-kv-table>`:a`<p class="muted">Not curated yet${this.readOnly?c:a` · ${this.link({name:"curate",id:e.id},"Add business context")}`}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return c;let n=e.fields.map(s=>{let o=xr(s);return{id:s.name,cells:[a`<span class="mono">${s.name}</span>${s.isKey?a` <span class="meta">key</span>`:c}`,s.role?.replace(/_/g," ")??"",a`<span class="mono">${yr(s)}</span>`,s.description??""],detail:o.length?a`<erpl-kv-table .entries=${o}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${Ge(e.id,a`<erpl-divided-table .header=${["Name","Role","Type","Description"]}
          .columns=${[3,2,2,4]} .rows=${n}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.entity;if(e===void 0)return a`<p class="note">Loading…</p>`;if(e===null)return a`<p class="note">This entity is not in the catalog.</p>`;let n=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(e,n)} ${this.renderContext(e)}
      ${e.bw?a`<erpl-bw-section .entity=${e} .transport=${this.transport}></erpl-bw-section>`:c}
      ${this.renderFields(e)}
    </div>`}};F.styles=[T,k`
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
    `],u([v({attribute:"entity-id"})],F.prototype,"entityId",2),u([j({context:E,subscribe:!0}),v({attribute:!1})],F.prototype,"transport",2),u([v({attribute:"read-only",type:Boolean})],F.prototype,"readOnly",2),u([v({attribute:!1})],F.prototype,"now",2),u([b()],F.prototype,"entity",2),u([b()],F.prototype,"failure",2),u([b()],F.prototype,"menuOpen",2),F=u([C("erpl-entity-page")],F);var Qn=new Set(["hcpr_input","lineage","field_mapping","xref","elem-provider"]);function kt(t){return Qn.has(t.kind)||t.kind==="uses"&&t.fromObjectType!=="FUGR/FF"}var Pe=t=>kt(t)?0:1;function tt(t,r,e){let n=t==="depends-on";return[...r.filter(s=>kt(s)!==n).map(s=>({edge:s,side:"to"})),...e.filter(s=>kt(s)===n).map(s=>({edge:s,side:"from"}))]}function wr(t){let r=e=>g(e)?.slice(0,16);return[{label:"System",value:g(t.system_sid)},{label:t.domain==="BW"?"InfoArea":"Package",value:g(t.package_or_infoarea)},{label:"Changed by",value:g(t.changed_by)},{label:"Changed at",value:r(t.changed_at)},{label:"Extracted",value:r(t.extracted_at)}].filter(e=>!!e.value)}async function Ct(t){let r=await t(),e=[...r.edges];for(;r.nextCursor!==null;)r=await t(r.nextCursor),e.push(...r.edges);return e}var $r=(t,r)=>t.name<r.name?-1:t.name>r.name?1:t.what<r.what?-1:t.what>r.what?1:0;function _r(t,r,e){let n=r==="from"?t.fromId:t.toId,s=r==="from"?t.fromTechnicalName:t.toTechnicalName,o=r==="from"?t.fromDisplayName:t.toDisplayName;return{id:s===null?null:n,name:s??n,what:e,title:s===null?"Not in the catalog":o&&o!==s?o:void 0,unsure:s===null}}function kr(t){return[...new Map(t.map(({edge:e,side:n})=>[`${n==="from"?e.fromId:e.toId} ${e.kind}`,{rank:Pe(e),row:_r(e,n,et(e.kind))}])).values()].sort((e,n)=>e.rank-n.rank||$r(e.row,n.row)).map(({row:e})=>e)}function Cr(t,r){let e=new Map;for(let n of t){let s=n.depth??1,o=e.get(n.toId);n.toId!==r&&(!o||s<(o.depth??1))&&e.set(n.toId,n)}return[...e.values()].map(n=>({edge:n,depth:n.depth??1})).map(({edge:n,depth:s})=>({depth:s,row:_r(n,"to",`${s} ${s===1?"hop":"hops"}`)})).sort((n,s)=>n.depth-s.depth||$r(n.row,s.row)).map(({row:n})=>n)}var Tr=500,Rr=3,Sr=20,z=class extends w{constructor(){super(...arguments);this.entityId="";this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1;let{transport:n,entityId:s}=this;if(!n||!s)return;let o=async(l,m)=>{try{let x=await m();e===this.request&&(this.loaded={...this.loaded,[l]:x})}catch(x){let f=x instanceof Error?x.message:String(x);e===this.request&&(this.failures={...this.failures,[l]:f})}};o("provenance",async()=>wr(await n.callTool("catalog_get",{id:s})));let i=Promise.all([Ct(l=>n.edgesFrom(s,{maxResults:Tr,cursor:l})),Ct(l=>n.whereUsed(s,{maxResults:Tr,cursor:l}))]),d=async l=>kr(tt(l,...await i));o("depends-on",()=>d("depends-on")),o("used-by",()=>d("used-by")),o("downstream",async()=>{let l=await n.lineage(s,{maxDepth:Rr});return e===this.request&&(this.truncated=l.truncated),Cr(l.chain,s)}),o("drivers",async()=>(await n.driverTree(s)).filter(l=>l.formula).map(l=>({id:null,name:l.name,what:l.formula,mono:!0})))}renderRow(e){let n=e.id===null?null:{name:"entity",id:e.id},s=n?a`<a class="name mono" href=${M(n)}
          @click=${o=>I(this,o,n)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"} ${e.unsure?"unsure":""}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line">${s}<span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:c}
    </li>`}renderList(e,n){if(!n.length)return a`<p class="muted">None</p>`;let s=this.expanded.has(e)||n.length<=Sr;return a`<ul>${(s?n:n.slice(0,Sr)).map(o=>this.renderRow(o))}</ul>
      ${s?c:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${n.length}</button>`}`}renderSection(e,n,s,o){let i=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${n}></erpl-section-label>
      ${i!==void 0?a`<p class="error" role="alert">Could not load: ${i}</p>`:s===void 0?a`<p class="muted">Loading…</p>`:o(s)}
    </section>`}renderRows(e,n){return this.renderSection(e,n,this.loaded[e],s=>this.renderList(e,s))}render(){if(!this.entityId||!this.transport)return c;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,n=>a`<erpl-kv-table .entries=${n}></erpl-kv-table>`)}
      ${this.renderRows("depends-on","Depends on")} ${this.renderRows("used-by","Used by")}
      ${this.renderSection("downstream","Downstream",this.loaded.downstream,n=>a`${this.renderList("downstream",n)}
          ${this.truncated?a`<p class="meta">The data flow continues beyond ${Rr} hops.</p>`:c}`)}
      ${e?this.renderRows("drivers","Drivers"):c}`}};z.styles=[T,k`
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
    `],u([v({attribute:"entity-id"})],z.prototype,"entityId",2),u([j({context:E,subscribe:!0}),v({attribute:!1})],z.prototype,"transport",2),u([b()],z.prototype,"loaded",2),u([b()],z.prototype,"failures",2),u([b()],z.prototype,"expanded",2),u([b()],z.prototype,"truncated",2),z=u([C("erpl-entity-rail")],z);var Wn=100,Gn=50,Yn=150,N=class extends w{constructor(){super(...arguments);this.selectedId="";this.domain="";this.query="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.error="";this.searches=0}willUpdate(e){e.has("transport")&&(this.types=void 0,this.listings=new Map,this.loadTree()),e.has("query")&&this.query&&(this.text=this.query.trim()),(e.has("transport")||e.has("domain")||e.has("query"))&&this.text&&this.runSearch()}disconnectedCallback(){super.disconnectedCallback(),clearTimeout(this.timer),this.timer=void 0}async attempt(e){this.error="";try{await e()}catch(n){this.error=n instanceof Error?n.message:String(n)}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[n,s]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=n,this.subtypes=s)})}loadRows(e,n){let s=this.transport;if(s)return this.attempt(async()=>{let o=this.listings.get(e),i=await s.search("",{...n,maxResults:Wn,cursor:o?.nextCursor??void 0});s!==this.transport||this.listings.get(e)!==o||(this.listings=new Map(this.listings).set(e,{entities:[...o?.entities??[],...i.hits.map(d=>d.entity)],nextCursor:i.hasMore?i.nextCursor:null}))})}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let n=++this.searches,s=this.transport,o=this.text,i=e?this.hits:null;if(!o||!s){this.hits=null,this.error="";return}await this.attempt(async()=>{let d=await s.search(o,{domain:this.domain||void 0,maxResults:Gn,cursor:i?.nextCursor??void 0});n===this.searches&&(this.hits={entities:[...i?.entities??[],...d.hits.map(l=>l.entity)],nextCursor:d.hasMore?d.nextCursor:null})})}onInput(){this.text=this.input.value.trim(),clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),Yn)}toggle(e,n){let s=new Set(this.toggled);s.delete(e)||s.add(e),this.toggled=s,n&&s.has(e)&&!this.listings.has(e)&&n()}onKeyDown(e){let n=[...this.renderRoot.querySelectorAll("[data-item]")],s=e.composedPath()[0],o=n.indexOf(s),{key:i}=e;if(i==="ArrowDown")n[Math.min(o+1,n.length-1)]?.focus();else if(i==="ArrowUp"&&o>=0)(n[o-1]??this.input).focus();else if(i==="Enter"&&s===this.input)this.timer!==void 0?this.runSearch():this.hits?.entities[0]&&V(this,{name:"entity",id:this.hits.entities[0].id});else if(i==="ArrowRight"&&s.getAttribute("aria-expanded")==="false"||i==="ArrowLeft"&&s.getAttribute("aria-expanded")==="true")s.click();else return;e.preventDefault()}renderRow(e,n){let s={name:"entity",id:e.id},o=e.displayName&&e.displayName!==e.technicalName;return a`<a
      class="item row level-${n}"
      data-item
      href=${M(s)}
      aria-current=${e.id===this.selectedId?"page":c}
      @click=${i=>I(this,i,s)}
    >
      <span class="mono">${e.technicalName}</span>
      ${o?a`<span class="meta" title=${e.displayName}>${e.displayName}</span>`:c}
    </a>`}renderMore(e,n){return a`<button class="item more level-${e}" data-item @click=${n}>Show more</button>`}renderNode(e,n,s,o,i,d){return a`<button
      class="item node level-${o}"
      data-item
      aria-expanded=${String(i)}
      @click=${()=>this.toggle(e,d)}
    >
      <span class="name">${n}</span><span class="meta">${s}</span>
    </button>`}renderListing(e,n,s,o){let i=this.listings.get(e);if(!i)return c;let d=o?i.entities.filter(o):i.entities;return a`${d.map(l=>this.renderRow(l,s))}
    ${i.nextCursor!==null?this.renderMore(s,()=>this.loadRows(e,n)):c}`}renderType({domain:e,objectType:n,count:s}){let o=`${e}/${n}`,i=this.toggled.has(o),d={domain:e,objectType:n},l=this.subtypes.filter(f=>f.domain===e&&f.objectType===n),m=s>l.reduce((f,h)=>f+h.count,0),x=m?()=>this.loadRows(o,d):void 0;return a`${this.renderNode(o,n,s,1,i,x)}
    ${i?a`${l.map(f=>{let h=`${o}/${f.objectSubtype}`,y={...d,objectSubtype:f.objectSubtype},$=this.toggled.has(h);return a`${this.renderNode(h,f.objectSubtype,f.count,2,$,()=>this.loadRows(h,y))}
          ${$?this.renderListing(h,y,3):c}`})}
        ${m?this.renderListing(o,d,2,f=>!f.objectSubtype):c}`:c}`}renderTree(){if(!this.types)return c;let e=this.types.filter(n=>!this.domain||n.domain===this.domain);return e.length?[...new Set(e.map(n=>n.domain))].map(n=>{let s=e.filter(d=>d.domain===n),o=!this.toggled.has(n),i=s.reduce((d,l)=>d+l.count,0);return a`${this.renderNode(n,n,i,0,o)}
      ${o?s.map(d=>this.renderType(d)):c}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderHits(e){return e.entities.length?a`${e.entities.map(n=>this.renderRow(n,0))}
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
            <a href=${M({name:"discover"})} @click=${e=>I(this,e,{name:"discover"})}>All domains</a>
          </div>`:c}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};N.styles=[T,k`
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
    `],u([v({attribute:"selected-id"})],N.prototype,"selectedId",2),u([v()],N.prototype,"domain",2),u([v()],N.prototype,"query",2),u([j({context:E,subscribe:!0}),v({attribute:!1})],N.prototype,"transport",2),u([b()],N.prototype,"types",2),u([b()],N.prototype,"subtypes",2),u([b()],N.prototype,"toggled",2),u([b()],N.prototype,"listings",2),u([b()],N.prototype,"text",2),u([b()],N.prototype,"hits",2),u([b()],N.prototype,"error",2),u([Wt("input")],N.prototype,"input",2),N=u([C("erpl-catalog-explorer")],N);var ae=class extends w{constructor(){super(...arguments);this.selectedId="";this.domain=""}render(){return a`<erpl-catalog-explorer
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
      </div>`}};ae.styles=[T,k`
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
    `],u([v({attribute:"selected-id"})],ae.prototype,"selectedId",2),u([v()],ae.prototype,"domain",2),u([j({context:E,subscribe:!0}),v({attribute:!1})],ae.prototype,"transport",2),ae=u([C("erpl-discover")],ae);var Or=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],rt=(t,r)=>t<r?-1:t>r?1:0;function Er(t){let r=new Map;for(let e of t){let n=g(e.package_or_infoarea);if(!n)continue;let s=g(e.domain)??"",o=s==="BW",i=g(e.system_sid)??"",d=`${o?"infoarea":"package"} ${i} ${n}`,l=r.get(d)??{key:d,name:n,infoarea:o,sid:i,domains:[],count:0};l.domains.includes(s)||(l.domains=[...l.domains,s].sort(rt)),l.count+=1,r.set(d,l)}return[...r.values()].sort((e,n)=>rt(e.domains[0],n.domains[0])||rt(e.name,n.name)||rt(e.sid,n.sid))}function jr(t){let r=t.next_cursor;return{hits:_(t.hits),next:t.has_more===!0&&typeof r=="number"?r:null}}var Ar=t=>/^[\w./<>-]+$/.test(t)?t:`'${t.replaceAll("'","'\\''")}'`;function Nr(t,r,e){let n=t.infoarea?"--infoarea":"--package";return`erpl-adt catalog build --sid ${Ar(r||"<SID>")} ${n} ${Ar(t.name)} --format ${e}`}var Xn=500,q=class extends w{constructor(){super(...arguments);this.error="";this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let n=[],s;do{let o=jr(await e.callTool("catalog_search",{query:"",max_results:Xn,cursor:s}));n.push(...o.hits),s=o.next??void 0}while(s!==void 0&&e===this.transport);e===this.transport&&(this.scopes=Er(n))}catch(n){e===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,n){let s=new Set(e.map(o=>o.sid)).size>1;return a`<section>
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
            ${s?a`<span class="meta mono">${o.sid}</span>`:c}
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
              @change=${()=>{this.format=e.key,this.copied="no"}}
            />
            <div class="top"><span class="title">${e.title}</span><erpl-pill>${e.badge}</erpl-pill></div>
            <p class="muted">${e.text}</p>
          </label>`)}
      </div>
    </section>`}renderCommand(e){let n=e.sid||this.typedSid,s=Nr(e,n,this.format),o=this.format==="openmetadata"&&!e.domains.some(i=>i==="DDIC"||i==="CDS");return a`<section>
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
              @input=${i=>{let d=i.target;this.typedSid=d.value.trim().toUpperCase(),this.copied="no"}}
            />
          </div>`}
      <div class="command">
        <code class="mono">${s}</code>
        <button type="button" ?disabled=${!n} @click=${()=>this.copy(s)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:c}
      ${o?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:c}
      <p class="note meta">
        Run it on a machine that reaches the system. It uses the connection saved by
        <span class="mono">erpl-adt login</span> and prints the export.
      </p>
    </section>`}render(){let e=this.scopes,n=e?.find(s=>s.key===this.selected)??e?.[0];return a`
      <erpl-page-header title="Export" subtitle="Build a fresh feed from SAP with the command line"></erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${e&&n?[this.renderScopes(e,n),this.renderFormats(),this.renderCommand(n)]:c}
      ${e&&!n?a`<p class="meta">
            No package or InfoArea in the catalog yet. Fill it with <span class="mono">erpl-adt catalog sync</span>.
          </p>`:c}
      ${this.transport&&!e&&!this.error?a`<p class="meta">Loading…</p>`:c}
    `}};q.styles=[T,te,k`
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
    `],u([j({context:E,subscribe:!0}),v({attribute:!1})],q.prototype,"transport",2),u([b()],q.prototype,"scopes",2),u([b()],q.prototype,"error",2),u([b()],q.prototype,"selected",2),u([b()],q.prototype,"format",2),u([b()],q.prototype,"typedSid",2),u([b()],q.prototype,"copied",2),q=u([C("erpl-feed-export")],q);var Re=(t,r,e=!1)=>r?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${t}</span>`:a`<span class=${e?"mono":""}>${t}</span>`;function Dr(t,r){return r==="from"?{id:t.fromId,name:t.fromTechnicalName,type:t.fromObjectType,label:t.fromDisplayName}:{id:t.toId,name:t.toTechnicalName,type:t.toObjectType,label:t.toDisplayName}}var Pr=(t,r)=>t.resolution!==""&&t.resolution!=="resolved"||Dr(t,r).name===null;function Br(t,r,e,n,s){let o=Dr(t,r);return{id:t.id,cells:[Re(o.name??o.id,e,o.name!==null),Re(o.type??"",e),Re(o.name===null?"Not in the catalog":o.label??"",e),Re(n,e)],...o.name===null?{}:{onClick:()=>s(o.id)}}}function Mr(t,r){return{header:["Name","Type","Description","Relationship"],columns:[3,1,4,2],rows:[...t].sort((e,n)=>Pe(e.edge)-Pe(n.edge)).map(({edge:e,side:n})=>{let s=Pr(e,n),o=e.resolution!==""&&e.resolution!=="resolved"?` · ${e.resolution}`:"";return Br(e,n,s,`${et(e.kind)}${o}`,r)})}}function Ir(t,r){let e=new Map,n=new Set;for(let s of t){let o=e.get(s.toId);(!o||(s.depth??0)<(o.depth??0))&&e.set(s.toId,s),Pr(s,"to")||n.add(s.toId)}return{header:["Name","Type","Description","Hops"],columns:[3,1,4,2],rows:[...e.values()].sort((s,o)=>(s.depth??0)-(o.depth??0)).map(s=>({...Br(s,"to",!n.has(s.toId),String(s.depth??""),r),id:s.toId}))}}function Lr(t){return{header:["Field","Formula"],columns:[1,3],rows:t.map(r=>({id:r.name,cells:[Re(r.name,!1,!0),Re(r.formula,!1,!0)]}))}}var Tt={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},drivers:{label:"Drivers",empty:"No calculated fields"}},Rt=t=>t.out!==null||t.in!==null,Ur=t=>t instanceof Error?t.message:String(t),L=class extends w{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.failure="";this.moreFailure="";this.loadingMore=!1;this.headerRequest=0;this.request=0}get current(){return ne.includes(this.lens)?this.lens:"used-by"}willUpdate(e){let n=e.has("entityId")||e.has("transport");n&&this.loadEntity(),(n||e.has("lens"))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let n=await this.transport.getEntity(this.entityId);e===this.headerRequest&&(this.entity=n)}catch{}}async fetch(e,n){let s=this.entityId;switch(n){case"used-by":case"depends-on":return{lens:n,...await this.page(e,n)};case"downstream":return{lens:n,lineage:await e.lineage(s)};case"drivers":return{lens:n,fields:await e.driverTree(s)}}}async page(e,n,s){let o=this.entityId,i={edges:[],hasMore:!1,nextCursor:null},d=(x,f)=>f===null?Promise.resolve(i):x(f),l=s,m=[];do{let[x,f]=await Promise.all([d(h=>e.edgesFrom(o,h===void 0?{}:{cursor:h}),l?.out),d(h=>e.whereUsed(o,h===void 0?{}:{cursor:h}),l?.in)]);l={out:x.nextCursor,in:f.nextCursor},m=tt(n,x.edges,f.edges)}while(!m.length&&Rt(l));return{neighbors:m,next:l}}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,!(!this.transport||!this.entityId))try{let n=await this.fetch(this.transport,this.current);e===this.request&&(this.data=n)}catch(n){e===this.request&&(this.failure=Ur(n))}}async loadMore(){let e=this.data;if(!this.transport||!e||!("neighbors"in e)||!Rt(e.next)||this.loadingMore)return;let n=this.request;this.loadingMore=!0,this.moreFailure="";try{let s=await this.page(this.transport,e.lens,e.next);if(n!==this.request)return;this.data={lens:e.lens,neighbors:[...e.neighbors,...s.neighbors],next:s.next}}catch(s){n===this.request&&(this.moreFailure=Ur(s))}n===this.request&&(this.loadingMore=!1)}show(e){this.lens=e,V(this,{name:"relate",id:this.entityId,lens:e})}async onTabKey(e){let n=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!n)return;e.preventDefault();let s=ne[(ne.indexOf(this.current)+n+ne.length)%ne.length];this.show(s),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return c;let n={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${M(n)} @click=${s=>I(this,s,n)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){let n=s=>V(this,{name:"entity",id:s});switch(e.lens){case"used-by":case"depends-on":return Mr(e.neighbors,n);case"downstream":return Ir(e.lineage.chain,n);case"drivers":return Lr(e.fields)}}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:c;let n=this.table(e);return a`
      ${Ge(e.lens,a`<erpl-divided-table .header=${n.header} .columns=${n.columns} .rows=${n.rows}
          empty-text=${Tt[e.lens].empty}></erpl-divided-table>`)}
      ${e.lens==="downstream"&&e.lineage.truncated?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:c}
      ${"neighbors"in e&&Rt(e.next)?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:c}
          </div>`:c}
    `}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar" role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
        ${ne.map(n=>a`<button role="tab" aria-selected=${String(n===e)}
            tabindex=${n===e?"0":"-1"} @click=${()=>this.show(n)}>${Tt[n].label}</button>`)}
      </div>
      <div role="tabpanel" aria-label=${Tt[e].label}>${this.renderLens()}</div>
    `}};L.styles=[T,k`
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
    `],u([v({attribute:"entity-id"})],L.prototype,"entityId",2),u([v()],L.prototype,"lens",2),u([j({context:E,subscribe:!0}),v({attribute:!1})],L.prototype,"transport",2),u([b()],L.prototype,"entity",2),u([b()],L.prototype,"data",2),u([b()],L.prototype,"failure",2),u([b()],L.prototype,"moreFailure",2),u([b()],L.prototype,"loadingMore",2),L=u([C("erpl-relationships")],L);var Hr=t=>t.slice(0,16);function Zn(t){let[r,e,n]=t.slice(0,10).split("-").map(Number);return!r||!e||!n?Hr(t):`${Ze(new Date(r,e-1,n),new Date)} ${t.slice(11,16)}`}function Fr(t,r){if(t==="ok"||t==="")return c;let e=t.charAt(0).toUpperCase()+t.slice(1);return a`<erpl-pill slot=${r??c} kind="warning">${e}</erpl-pill>`}var qr=t=>t.finishedAt||t.startedAt,le=class extends w{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[n,s]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:n,runs:s})}catch(n){e===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}renderStrip(e){let n=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${n.map(([s,o,i])=>a`<div class="stat">
          <div class="caps">${s.toUpperCase()}</div>
          <div class="value ${i?"warn":""}">${o}</div>
        </div>`)}
    </div>`}renderRuns(e){let n=e.map(s=>({id:s.id,cells:[a`<span class="mono">${Hr(qr(s))}</span>`,s.scope,a`<span class="muted">${s.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${ur(s)}</span>${Fr(s.status)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[2,3,2,4]}
        .rows=${n}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${Zn(qr(e))} · ${e.scope}`:""}>
        ${e?Fr(e.status,"pill"):c}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:c}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:c}
    `}};le.styles=[T,te,k`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],u([j({context:E,subscribe:!0}),v({attribute:!1})],le.prototype,"transport",2),u([b()],le.prototype,"data",2),u([b()],le.prototype,"error",2),le=u([C("erpl-sync-status")],le);var Z=class extends w{constructor(){super();this.route={name:"discover"};this.addEventListener(yt,e=>{e.stopPropagation(),this.router?.navigate(e.detail.route)})}connectedCallback(){super.connectedCallback(),this.router=new Qe,this.route=this.router.route,this.router.subscribe(e=>this.route=e)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <main class=${e?"flush":""}>${this.view(this.route)}</main>`}view(e){switch(e.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${e.name==="entity"?e.id:""}
          domain=${e.name==="discover"&&e.domain||c}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${e.id} lens=${e.lens??"used-by"}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${e.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export></erpl-feed-export>`}}};Z.styles=[T,k`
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
    `],u([vt({context:E}),v({attribute:!1})],Z.prototype,"transport",2),u([b()],Z.prototype,"route",2),Z=u([C("erpl-app-shell")],Z);var Jr=t=>Object.entries(R(t)??{}).flatMap(([r,e])=>{let n=p(e);return n===null?[]:[[r,n]]});function es(t){let r=p(t.low),e=p(t.high),n=[r,e].filter(Boolean).join(" – "),s=[p(t.op),n].filter(Boolean).join(" ");return{field:p(t.field)??p(t.name)??"",condition:s&&`${A(t.excluding)?"not ":""}${s}`,selected:A(t.selected)??!1,routine:p(t.routine)}}function zr(t){let r=R(t.dtp_settings);return r?{type:p(r.dtp_type),sourceName:p(r.source_name),sourceType:p(r.source_type),sourceSystem:p(r.source_system),targetName:p(r.target_name),targetType:p(r.target_type),updateMode:p(r.request_selection_mode),semanticGroup:J(r.semantic_groups),filterRoutine:p(r.filter_routine),settings:[r.extraction,r.execution,r.runtime,r.error_handling,r.dtp_execution,r.settings].flatMap(Jr),flow:_(R(r.definition)?.program_flow).map(e=>p(e.name)??p(e.id)??"").filter(Boolean),filters:_(t.dtp_filters).sort((e,n)=>(S(e.ordinal)??0)-(S(n.ordinal)??0)).map(es)}:null}var ts={true:"Yes",false:"No"},rs={real_time:"Real-time delta",gen_delta_field:"Generic delta field",gen_delta_type:"Generic delta type",decimal_character:"Decimal character"},ns=t=>t.replace(/^#\/\/\/[^/]*\//,"");function Vr(t){let r=R(t.rsds_settings);if(!r)return null;let e=R(r.adapter),n=R(r.delta),s=_(e?.generic_property).map(o=>`${p(o.attribute)}=${p(o.value)??""}`);return{sourceSystem:p(r.source_system),type:p(r.rsds_type),deltaProcess:p(r.delta_process),applicationComponent:p(r.application_component),adapter:e&&([p(e.name)??p(e.kind),...s].filter(Boolean).join(" · ")||null),delta:[n?.properties,n?.generic_delta,n?.conversion].flatMap(Jr).filter(([o,i])=>!(o==="delta"&&i===r.delta_process)).map(([o,i])=>[rs[o]??o,ts[i]??ns(i)]),segments:_(r.segments).map(o=>({id:p(o.id)??"",description:p(o.description),psaVersion:p(R(o.technical_segment_info)?.psa_version),dateFrom:p(o.date_from_field),dateTo:p(o.date_to_field),language:p(o.language_field)})),fields:_(t.rsds_fields).map(o=>({name:p(o.name)??"",dataType:p(o.data_type),conversion:p(o.conversion_routine),transfer:A(o.transfer)}))}}var Kr=["rows","columns","free"],ss={Equal:"=",NotEqual:"<>",GreaterThan:">",GreaterEqual:">=",LessThan:"<",LessEqual:"<=",TopN:"top",BottomN:"bottom",TopPercent:"top %",BottomPercent:"bottom %"},Be=t=>p(R(t.description)?.value);function St(t){return[..._(t.members),..._(t.child_members)].flatMap(r=>[r,...St(r)])}function os(t){let r=e=>{let n=p(R(t[`${e}_value`])?.value);if(n===null)return null;let s=p(t[`${e}_value_desc`]);return s&&s!==n?`${n} (${s})`:n};return[r("from"),r("to")].filter(Boolean).join(" – ")}function Qr(t){let r=p(t.operator)??"Equal",e=os(t),n=r==="Between"?"":ss[r]??r;return`${A(t.exclude)?"not ":""}${[n,e].filter(Boolean).join(" ")}`}function is(t){return _(R(t.default_values)?.selections).flatMap(e=>_(e.tokens).map(Qr))}function as(t,r){let e=p(R(t.first_member)?.member),n=S(t.alert_level);return[e&&r.get(e),Qr(t),n===null?null:`(alert ${n})`].filter(Boolean).join(" ")}function ls(t,r){return["condition","exception"].flatMap(e=>_(t[`${e}s`]).map((n,s)=>({name:Be(n)??`${e==="condition"?"Condition":"Exception"} ${s+1}`,kind:e,active:A(n.active)??!0,rules:_(n.tokens).map(o=>as(o,r))})))}function Wr(t){if(!Array.isArray(t.query_components))return null;let r=_(t.query_components).sort((h,y)=>(S(h.ordinal)??0)-(S(y.ordinal)??0)),e=R(r.find(h=>h.role==="component")?.definition)??{},n=R(e.main_component)??{},s=_(e.sub_components),o=h=>p(h.component_type)??"",i=new Map,d=new Map;for(let h of Kr)for(let y of _(n[h])){let $=p(y.info_object_name);$&&i.set(`${h}/${$}`,y);for(let O of St(y)){let H=p(O.id),ee=Be(O);H&&ee&&d.set(H,ee)}}let l=Kr.flatMap(h=>r.filter(y=>y.role===h).map(y=>{let $=p(y.name)??"",O=i.get(`${h}/${$}`),H=O?.kind==="CustomDimension",ee=O&&H?St(O).map(Be).filter(Boolean).join(", "):"",Ot=O?Be(O):null;return{axis:h,name:$,structure:H,title:ee?[Ot,ee].filter(Boolean).join(": "):Ot}})),m=r.filter(h=>h.role==="filter"&&p(h.formula)!==null).map(h=>({name:p(h.name)??"",condition:p(h.formula),kind:R(h.attributes)?.usageType==="asFilter"?"Fixed":"Default"})),x=r.filter(h=>o(h)==="VARIABLE").map(h=>{let y=p(h.name)??"",$=s.find(O=>O.technical_name===y)??{};return{name:y,description:Be($),infoObject:p($.info_object)??p(R(h.attributes)?.infoObject),type:p($.type),represents:p($.represents),inputType:p($.input_type),processing:p($.proc_type),defaults:is($)}}),f=r.filter(h=>o(h)==="RESTRICTEDMEASURE"||o(h)==="CALCULATEDMEASURE"||(h.role==="member"||h.role==="definition")&&(o(h)==="selection"||o(h)==="formula")).map(h=>{let y=p(h.formula),$=o(h)==="RESTRICTEDMEASURE"||o(h)==="selection"&&(Array.isArray(h.restrictions)||!!y?.includes(" WHERE ")),O=p(h.exception_aggregation),H=p(h.exception_ref_iobj);return{name:p(h.name)??"",kind:$?"restricted":o(h)==="selection"?"basic":"calculated",definition:y,exception:O&&[O,H].filter(Boolean).join(" by ")}});return{infoProvider:p(e.info_provider),characteristics:l,filters:m,variables:x,keyFigures:f,conditions:ls(n,d)}}function cs(t){return{periods:S(t.periods),calculationType:p(t.calculation_type),stockKeyfigure:p(t.stock_keyfigure),demandKeyfigure:p(t.demand_keyfigure),timeGranularity:p(t.time_granularity)}}function ds(t){let r=R(t.infoobject);if(!r)return null;let e=R(r.stock_coverage),n=p(r.iobj_type),s=p(r.inventory_type);return{iobjType:n,aggregation:p(r.aggregation),exceptionAggregation:p(r.exception_aggregation),exceptionRefIobj:p(r.exception_ref_iobj),unitIobj:p(r.unit_iobj),fixedUnit:p(r.fixed_unit),fixedCurrency:p(r.fixed_currency),decimals:S(r.decimals),inventoryType:s,inflowIobj:p(r.inflow_iobj),outflowIobj:p(r.outflow_iobj),valueChangeIobj:p(r.value_change_iobj),stockCoverage:e&&cs(e),hasMasterData:A(r.has_master_data),hasTexts:A(r.has_texts),textsLanguageDependent:A(r.texts_language_dependent),textsTimeDependent:A(r.texts_time_dependent),hasHierarchies:A(r.has_hierarchies),hierarchyTimeDependency:p(R(r.hierarchy_props)?.time_dependency),compounding:J(_(t.iobj_compounding).map(o=>o.compound_iobj)),attributes:_(t.iobj_attributes).map(o=>({name:p(o.attribute_iobj)??"",type:p(o.attr_type),timeDependent:A(o.time_dependent),navName:p(o.nav_name)})),isKeyFigure:n==="KYF",isNonCumulative:s==="1"||s==="2"}}var Gr={activate_data:["Activate data","activateData"],write_changelog:["Write change log","writeChangelog"],unique_records:["Unique data records","uniqueDataRecords"],direct_update:["Direct update","directUpdate"],planning_mode:["Planning mode","planningMode"],is_ncum:["Non-cumulative key figures","isNcum"],snapshot:["Snapshot scenario","snapShotScenario"],cube_delta_only:["Cube delta only","cubeDeltaOnly"]};function ps(t){let r=R(t.adso_settings);if(!r)return null;let e=new Set(["ncumtim",...Object.values(Gr).map(([,o])=>o)]),n=[];for(let[o,[i]]of Object.entries(Gr)){let d=A(r[o]);d!==null&&n.push({label:i,value:d?"Yes":"No"})}let s=p(r.ncum_time);s!==null&&n.push({label:"Non-cumulative time characteristic",value:s});for(let[o,i]of Object.entries(R(r.settings)??{})){let d=p(i);!e.has(o)&&d!==null&&n.push({label:o,value:d})}return{modelType:p(r.model_type),rows:n}}function us(t){let r={};for(let[e,n]of Object.entries(t)){let s=p(n);s!==null&&(r[e]=s)}return r.join_type===r.joinType&&delete r.join_type,{leftFields:J(t.left_fields),rightFields:J(t.right_fields),properties:r}}function ms(t){return["hcpr_settings","hcpr_nodes","hcpr_inputs","hcpr_mappings"].some(e=>e in t)?{nodes:_(t.hcpr_nodes).map(e=>({name:p(e.node)??"",type:p(e.node_type),isDefault:A(e.is_default)??!1,joins:_(e.joins).map(us)})),inputs:_(t.hcpr_inputs).map(e=>({node:p(e.node)??"",input:p(e.input)??"",alias:p(e.alias),provider:p(e.provider),providerType:p(e.provider_type)})),mappings:_(t.hcpr_mappings).map(e=>({node:p(e.node)??"",input:p(e.input)??"",target:p(e.target_field)??"",source:p(e.source_field),constant:typeof e.constant=="string"?e.constant:null,isNull:A(e.is_null)??!1}))}:null}function hs(t){if(!["trfn_settings","trfn_rules","trfn_routines"].some(n=>n in t))return null;let e=R(t.trfn_settings);return{sourceName:p(e?.source_name),sourceType:p(e?.source_type),targetName:p(e?.target_name),targetType:p(e?.target_type),rules:_(t.trfn_rules).map(n=>({ruleId:p(n.rule_id),groupId:p(n.group_id),ruleType:p(n.rule_type),kind:p(n.kind),sourceFields:J(n.source_fields),targetFields:J(n.target_fields),formula:p(n.formula),constant:p(n.constant),lookupObject:p(n.lookup_object),lookupType:p(n.lookup_type),routineClass:p(n.routine_class),routineMethod:p(n.routine_method)})),routines:_(t.trfn_routines).map(n=>({kind:p(n.kind),className:p(n.class_name),method:p(n.method),field:p(n.field),source:p(n.abap_source)}))}}function Yr(t){if(!D(t))return null;let r=J(t.unknown_parts);return{raw:t,infoObject:ds(t),adso:ps(t),hcpr:ms(t),trfn:hs(t),query:Wr(t),dtp:zr(t),rsds:Vr(t),schemaComplete:A(t.schema_complete)??!0,unknownParts:r,unknownPartsTotal:S(t.unknown_parts_total)??r.length}}function fs(t){let r=R(t?.exception_aggregation),e=p(r?.type);if(!r||e===null)return null;let n=J(r.ref_characteristics),s=n.length?n.join(", "):p(r.ref_characteristic);return s===null?e:`${e} by ${s}`}function gs(t){let r=R(t.annotations);return{name:g(t.name)??"",dataType:g(t.data_type),role:g(t.role),description:g(t.description),length:S(t.length),decimals:S(t.decimals),aggregation:g(t.aggregation),unit:g(t.unit),formula:g(t.formula),isKey:A(t.is_key)??!1,checkTable:g(t.check_table),fixedValues:Array.isArray(t.fixed_values)?t.fixed_values:null,sourceExpression:g(t.source_expression),annotations:Array.isArray(t.annotations)?t.annotations:null,notes:r,exceptionAggregation:fs(r),nonCumulative:r?.non_cumulative===!0}}function nt(t){let r=g(t.biz_curated_by),e=g(t.biz_curated_at);return{id:g(t.id)??"",domain:g(t.domain)??"",objectType:g(t.object_type)??"",objectSubtype:g(t.object_subtype),technicalName:g(t.technical_name)??"",displayName:g(t.display_name)??"",packageOrInfoarea:g(t.package_or_infoarea),bizDefinition:g(t.biz_definition),bizOwner:g(t.biz_owner),bizLob:g(t.biz_lob),bizConfidentiality:g(t.biz_confidentiality),bizCuratedBy:r,bizCuratedAt:e,extractedAt:g(t.extracted_at),changedAt:g(t.changed_at),sourceTable:g(t.source_table),fields:_(t.fields).map(gs),bw:Yr(t.bw),isCurated:r!==null||e!==null}}function Xr(t){return{hits:_(t.hits).map(r=>({entity:nt(r),score:typeof r.score=="number"?r.score:0})),hasMore:A(t.has_more)??!1,nextCursor:S(t.next_cursor)}}function Zr(t){return{id:g(t.id)??"",fromId:g(t.from_id)??"",toId:g(t.to_id)??"",kind:g(t.kind)??"",resolution:g(t.resolution)??"",detail:R(t.detail),depth:S(t.depth),fromTechnicalName:g(t.from_technical_name),fromObjectType:g(t.from_object_type),fromDisplayName:g(t.from_display_name),toTechnicalName:g(t.to_technical_name),toObjectType:g(t.to_object_type),toDisplayName:g(t.to_display_name)}}function At(t){return{edges:_(t.edges).map(Zr),hasMore:A(t.has_more)??!1,nextCursor:S(t.next_cursor)}}function en(t){return{chain:_(t.chain).map(Zr),truncated:A(t.truncated)??!1,truncatedBy:g(t.truncated_by)}}function tn(t){return _(t.fields).map(r=>({name:g(r.name)??"",formula:g(r.formula)??""}))}function vs(t){return{id:g(t.id)??"",startedAt:g(t.started_at)??"",finishedAt:g(t.finished_at)??"",mode:g(t.mode)??"",scope:g(t.scope)??"",added:S(t.added)??0,changed:S(t.changed)??0,removed:S(t.removed)??0,unchanged:S(t.unchanged)??0,status:g(t.status)??""}}function rn(t){return _(t.runs).map(vs)}function nn(t){let r=R(t.cache_last_run);return{entityCount:S(t.entity_count)??0,fieldCount:S(t.field_count)??0,edgeCount:S(t.edge_count)??0,unresolvedEdgeCount:S(t.unresolved_edge_count)??0,curatedEntityCount:S(t.curated_entity_count)??0,schemaVersion:S(t.schema_version)??0,cacheSyncedAt:g(t.cache_synced_at),cacheLastRun:r&&{finishedAt:g(r.finished_at)??"",scope:g(r.scope)??"",status:g(r.status)??""}}}function sn(t){return{domain:g(t.domain)??"",objectType:g(t.object_type)??"",count:S(t.count)??0}}function on(t){return _(t.types).map(sn)}function an(t){return _(t.subtypes).map(r=>({...sn(r),objectSubtype:g(r.object_subtype)??""}))}var P=class extends Error{constructor(e,n,s){super(n);this.kind=e;this.name="CatalogError";this.code=s}};function ln(t){let{code:r,message:e}=t??{};return new P("rpc",typeof e=="string"?e:"Unknown MCP error",typeof r=="number"?r:void 0)}function cn(t){if(t instanceof P)return t;let r=t instanceof Error?t.message:String(t);return new P("transport",r)}var bs=t=>Object.fromEntries(Object.entries(t).filter(([,r])=>r!==void 0));function ys(t){let r=Array.isArray(t.content)?t.content[0]:void 0,e=D(r)&&typeof r.text=="string"?r.text:"The tool failed";try{let n=JSON.parse(e),s=D(n)&&D(n.error)?n.error:n;if(D(s)&&typeof s.message=="string")return new P("tool",s.message)}catch{}return new P("tool",e)}function xs(t){if(!D(t))throw new P("protocol","Empty response from the MCP server");if(t.isError===!0)throw ys(t);if(D(t.structuredContent))return t.structuredContent;let r=Array.isArray(t.content)?t.content[0]:void 0;if(D(r)&&typeof r.text=="string"){try{let e=JSON.parse(r.text);if(D(e))return e}catch{}throw new P("protocol","The tool returned no JSON object")}throw new P("protocol","The tool returned no content")}var st=class{async callTool(r,e={}){return xs(await this.toolsCall(r,bs(e)))}async search(r,e={}){return Xr(await this.callTool("catalog_search",{query:r,mode:e.mode,max_results:e.maxResults,cursor:e.cursor,domain:e.domain,object_type:e.objectType,subtype:e.objectSubtype,curated_only:e.curatedOnly}))}async getEntity(r){try{return nt(await this.callTool("catalog_get",{id:r}))}catch(e){if(e instanceof P&&e.message.startsWith("No entity with id"))return null;throw e}}async whereUsed(r,e={}){let n={id:r,max_results:e.maxResults,cursor:e.cursor};return At(await this.callTool("catalog_where_used",n))}async edgesFrom(r,e={}){return At(await this.callTool("catalog_edges",{id:r,kinds:e.kinds?.length?e.kinds:void 0,max_results:e.maxResults,cursor:e.cursor}))}async lineage(r,e={}){let n={id:r,max_depth:e.maxDepth};return en(await this.callTool("catalog_lineage",n))}async driverTree(r){return tn(await this.callTool("catalog_driver_tree",{id:r}))}async syncStatus(r={}){let e={max_results:r.maxResults};return rn(await this.callTool("catalog_sync_status",e))}async stats(){return nn(await this.callTool("catalog_stats"))}async objectTypes(r){let e={query:r||void 0};return on(await this.callTool("catalog_object_types",e))}async objectSubtypes(r){let e={query:r||void 0};return an(await this.callTool("catalog_object_subtypes",e))}async annotate(r,e){let{definition:n,owner:s,lob:o,confidentiality:i}=e;await this.callTool("catalog_annotate",{id:r,definition:n,owner:s,lob:o,confidentiality:i})}};var ot=class extends st{constructor(e={}){super();this.nextId=1;this.url=`${(e.baseUrl??"").replace(/\/+$/,"")}/mcp`,this.fetch=e.fetch??((n,s)=>fetch(n,s)),this.timeoutMs=e.timeoutMs??3e4}async toolsCall(e,n){let s,o;try{s=await this.fetch(this.url,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify({jsonrpc:"2.0",id:this.nextId++,method:"tools/call",params:{name:e,arguments:n}}),signal:AbortSignal.timeout(this.timeoutMs)}),o=await s.text()}catch(d){throw cn(d)}let i;try{i=JSON.parse(o)}catch{}if(i?.error)throw ln(i.error);if(!s.ok)throw new P("transport",`The catalog server answered HTTP ${s.status}`);if(!i)throw new P("protocol","The catalog server did not answer with JSON");return i.result}};var dn=document.querySelector("erpl-app-shell");dn instanceof Z&&(dn.transport=new ot);
