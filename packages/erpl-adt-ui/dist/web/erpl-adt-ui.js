var Kr=Object.defineProperty;var Vr=Object.getOwnPropertyDescriptor;var p=(t,r,e,n)=>{for(var s=n>1?void 0:n?Vr(r,e):r,i=t.length-1,o;i>=0;i--)(o=t[i])&&(s=(n?o(r,e,s):o(s))||s);return n&&s&&Kr(r,e,s),s};var Oe=globalThis,Ee=Oe.ShadowRoot&&(Oe.ShadyCSS===void 0||Oe.ShadyCSS.nativeShadow)&&"adoptedStyleSheets"in Document.prototype&&"replace"in CSSStyleSheet.prototype,Ze=Symbol(),kt=new WeakMap,Ce=class{constructor(r,e,n){if(this._$cssResult$=!0,n!==Ze)throw Error("CSSResult is not constructable. Use `unsafeCSS` or `css` instead.");this.cssText=r,this.t=e}get styleSheet(){let r=this.o,e=this.t;if(Ee&&r===void 0){let n=e!==void 0&&e.length===1;n&&(r=kt.get(e)),r===void 0&&((this.o=r=new CSSStyleSheet).replaceSync(this.cssText),n&&kt.set(e,r))}return r}toString(){return this.cssText}},Tt=t=>new Ce(typeof t=="string"?t:t+"",void 0,Ze),y=(t,...r)=>{let e=t.length===1?t[0]:r.reduce((n,s,i)=>n+(o=>{if(o._$cssResult$===!0)return o.cssText;if(typeof o=="number")return o;throw Error("Value passed to 'css' function must be a 'css' function result: "+o+". Use 'unsafeCSS' to pass non-literal values, but take care to ensure page security.")})(s)+t[i+1],t[0]);return new Ce(e,t,Ze)},At=(t,r)=>{if(Ee)t.adoptedStyleSheets=r.map(e=>e instanceof CSSStyleSheet?e:e.styleSheet);else for(let e of r){let n=document.createElement("style"),s=Oe.litNonce;s!==void 0&&n.setAttribute("nonce",s),n.textContent=e.cssText,t.appendChild(n)}},et=Ee?t=>t:t=>t instanceof CSSStyleSheet?(r=>{let e="";for(let n of r.cssRules)e+=n.cssText;return Tt(e)})(t):t;var{is:Wr,defineProperty:Gr,getOwnPropertyDescriptor:Yr,getOwnPropertyNames:Qr,getOwnPropertySymbols:Xr,getPrototypeOf:Zr}=Object,Pe=globalThis,Rt=Pe.trustedTypes,en=Rt?Rt.emptyScript:"",tn=Pe.reactiveElementPolyfillSupport,_e=(t,r)=>t,ke={toAttribute(t,r){switch(r){case Boolean:t=t?en:null;break;case Object:case Array:t=t==null?t:JSON.stringify(t)}return t},fromAttribute(t,r){let e=t;switch(r){case Boolean:e=t!==null;break;case Number:e=t===null?null:Number(t);break;case Object:case Array:try{e=JSON.parse(t)}catch{e=null}}return e}},Ne=(t,r)=>!Wr(t,r),St={attribute:!0,type:String,converter:ke,reflect:!1,useDefault:!1,hasChanged:Ne};Symbol.metadata??=Symbol("metadata"),Pe.litPropertyMetadata??=new WeakMap;var W=class extends HTMLElement{static addInitializer(r){this._$Ei(),(this.l??=[]).push(r)}static get observedAttributes(){return this.finalize(),this._$Eh&&[...this._$Eh.keys()]}static createProperty(r,e=St){if(e.state&&(e.attribute=!1),this._$Ei(),this.prototype.hasOwnProperty(r)&&((e=Object.create(e)).wrapped=!0),this.elementProperties.set(r,e),!e.noAccessor){let n=Symbol(),s=this.getPropertyDescriptor(r,n,e);s!==void 0&&Gr(this.prototype,r,s)}}static getPropertyDescriptor(r,e,n){let{get:s,set:i}=Yr(this.prototype,r)??{get(){return this[e]},set(o){this[e]=o}};return{get:s,set(o){let d=s?.call(this);i?.call(this,o),this.requestUpdate(r,d,n)},configurable:!0,enumerable:!0}}static getPropertyOptions(r){return this.elementProperties.get(r)??St}static _$Ei(){if(this.hasOwnProperty(_e("elementProperties")))return;let r=Zr(this);r.finalize(),r.l!==void 0&&(this.l=[...r.l]),this.elementProperties=new Map(r.elementProperties)}static finalize(){if(this.hasOwnProperty(_e("finalized")))return;if(this.finalized=!0,this._$Ei(),this.hasOwnProperty(_e("properties"))){let e=this.properties,n=[...Qr(e),...Xr(e)];for(let s of n)this.createProperty(s,e[s])}let r=this[Symbol.metadata];if(r!==null){let e=litPropertyMetadata.get(r);if(e!==void 0)for(let[n,s]of e)this.elementProperties.set(n,s)}this._$Eh=new Map;for(let[e,n]of this.elementProperties){let s=this._$Eu(e,n);s!==void 0&&this._$Eh.set(s,e)}this.elementStyles=this.finalizeStyles(this.styles)}static finalizeStyles(r){let e=[];if(Array.isArray(r)){let n=new Set(r.flat(1/0).reverse());for(let s of n)e.unshift(et(s))}else r!==void 0&&e.push(et(r));return e}static _$Eu(r,e){let n=e.attribute;return n===!1?void 0:typeof n=="string"?n:typeof r=="string"?r.toLowerCase():void 0}constructor(){super(),this._$Ep=void 0,this.isUpdatePending=!1,this.hasUpdated=!1,this._$Em=null,this._$Ev()}_$Ev(){this._$ES=new Promise(r=>this.enableUpdating=r),this._$AL=new Map,this._$E_(),this.requestUpdate(),this.constructor.l?.forEach(r=>r(this))}addController(r){(this._$EO??=new Set).add(r),this.renderRoot!==void 0&&this.isConnected&&r.hostConnected?.()}removeController(r){this._$EO?.delete(r)}_$E_(){let r=new Map,e=this.constructor.elementProperties;for(let n of e.keys())this.hasOwnProperty(n)&&(r.set(n,this[n]),delete this[n]);r.size>0&&(this._$Ep=r)}createRenderRoot(){let r=this.shadowRoot??this.attachShadow(this.constructor.shadowRootOptions);return At(r,this.constructor.elementStyles),r}connectedCallback(){this.renderRoot??=this.createRenderRoot(),this.enableUpdating(!0),this._$EO?.forEach(r=>r.hostConnected?.())}enableUpdating(r){}disconnectedCallback(){this._$EO?.forEach(r=>r.hostDisconnected?.())}attributeChangedCallback(r,e,n){this._$AK(r,n)}_$ET(r,e){let n=this.constructor.elementProperties.get(r),s=this.constructor._$Eu(r,n);if(s!==void 0&&n.reflect===!0){let i=(n.converter?.toAttribute!==void 0?n.converter:ke).toAttribute(e,n.type);this._$Em=r,i==null?this.removeAttribute(s):this.setAttribute(s,i),this._$Em=null}}_$AK(r,e){let n=this.constructor,s=n._$Eh.get(r);if(s!==void 0&&this._$Em!==s){let i=n.getPropertyOptions(s),o=typeof i.converter=="function"?{fromAttribute:i.converter}:i.converter?.fromAttribute!==void 0?i.converter:ke;this._$Em=s;let d=o.fromAttribute(e,i.type);this[s]=d??this._$Ej?.get(s)??d,this._$Em=null}}requestUpdate(r,e,n,s=!1,i){if(r!==void 0){let o=this.constructor;if(s===!1&&(i=this[r]),n??=o.getPropertyOptions(r),!((n.hasChanged??Ne)(i,e)||n.useDefault&&n.reflect&&i===this._$Ej?.get(r)&&!this.hasAttribute(o._$Eu(r,n))))return;this.C(r,e,n)}this.isUpdatePending===!1&&(this._$ES=this._$EP())}C(r,e,{useDefault:n,reflect:s,wrapped:i},o){n&&!(this._$Ej??=new Map).has(r)&&(this._$Ej.set(r,o??e??this[r]),i!==!0||o!==void 0)||(this._$AL.has(r)||(this.hasUpdated||n||(e=void 0),this._$AL.set(r,e)),s===!0&&this._$Em!==r&&(this._$Eq??=new Set).add(r))}async _$EP(){this.isUpdatePending=!0;try{await this._$ES}catch(e){Promise.reject(e)}let r=this.scheduleUpdate();return r!=null&&await r,!this.isUpdatePending}scheduleUpdate(){return this.performUpdate()}performUpdate(){if(!this.isUpdatePending)return;if(!this.hasUpdated){if(this.renderRoot??=this.createRenderRoot(),this._$Ep){for(let[s,i]of this._$Ep)this[s]=i;this._$Ep=void 0}let n=this.constructor.elementProperties;if(n.size>0)for(let[s,i]of n){let{wrapped:o}=i,d=this[s];o!==!0||this._$AL.has(s)||d===void 0||this.C(s,void 0,i,d)}}let r=!1,e=this._$AL;try{r=this.shouldUpdate(e),r?(this.willUpdate(e),this._$EO?.forEach(n=>n.hostUpdate?.()),this.update(e)):this._$EM()}catch(n){throw r=!1,this._$EM(),n}r&&this._$AE(e)}willUpdate(r){}_$AE(r){this._$EO?.forEach(e=>e.hostUpdated?.()),this.hasUpdated||(this.hasUpdated=!0,this.firstUpdated(r)),this.updated(r)}_$EM(){this._$AL=new Map,this.isUpdatePending=!1}get updateComplete(){return this.getUpdateComplete()}getUpdateComplete(){return this._$ES}shouldUpdate(r){return!0}update(r){this._$Eq&&=this._$Eq.forEach(e=>this._$ET(e,this[e])),this._$EM()}updated(r){}firstUpdated(r){}};W.elementStyles=[],W.shadowRootOptions={mode:"open"},W[_e("elementProperties")]=new Map,W[_e("finalized")]=new Map,tn?.({ReactiveElement:W}),(Pe.reactiveElementVersions??=[]).push("2.1.2");var rt=globalThis,Ot=t=>t,je=rt.trustedTypes,Et=je?je.createPolicy("lit-html",{createHTML:t=>t}):void 0,nt="$lit$",G=`lit$${Math.random().toFixed(9).slice(2)}$`,st="?"+G,rn=`<${st}>`,ce=document,Ae=()=>ce.createComment(""),Re=t=>t===null||typeof t!="object"&&typeof t!="function",it=Array.isArray,Mt=t=>it(t)||typeof t?.[Symbol.iterator]=="function",tt=`[ 	
\f\r]`,Te=/<(?:(!--|\/[^a-zA-Z])|(\/?[a-zA-Z][^>\s]*)|(\/?$))/g,Pt=/-->/g,Nt=/>/g,ae=RegExp(`>|${tt}(?:([^\\s"'>=/]+)(${tt}*=${tt}*(?:[^ 	
\f\r"'\`<>=]|("|')|))|$)`,"g"),jt=/'/g,Dt=/"/g,Lt=/^(?:script|style|textarea|title)$/i,ot=t=>(r,...e)=>({_$litType$:t,strings:r,values:e}),a=ot(1),at=ot(2),Wn=ot(3),j=Symbol.for("lit-noChange"),c=Symbol.for("lit-nothing"),It=new WeakMap,le=ce.createTreeWalker(ce,129);function Bt(t,r){if(!it(t)||!t.hasOwnProperty("raw"))throw Error("invalid template strings array");return Et!==void 0?Et.createHTML(r):r}var Ut=(t,r)=>{let e=t.length-1,n=[],s,i=r===2?"<svg>":r===3?"<math>":"",o=Te;for(let d=0;d<e;d++){let l=t[d],g,_,h=-1,x=0;for(;x<l.length&&(o.lastIndex=x,_=o.exec(l),_!==null);)x=o.lastIndex,o===Te?_[1]==="!--"?o=Pt:_[1]!==void 0?o=Nt:_[2]!==void 0?(Lt.test(_[2])&&(s=RegExp("</"+_[2],"g")),o=ae):_[3]!==void 0&&(o=ae):o===ae?_[0]===">"?(o=s??Te,h=-1):_[1]===void 0?h=-2:(h=o.lastIndex-_[2].length,g=_[1],o=_[3]===void 0?ae:_[3]==='"'?Dt:jt):o===Dt||o===jt?o=ae:o===Pt||o===Nt?o=Te:(o=ae,s=void 0);let C=o===ae&&t[d+1].startsWith("/>")?" ":"";i+=o===Te?l+rn:h>=0?(n.push(g),l.slice(0,h)+nt+l.slice(h)+G+C):l+G+(h===-2?d:C)}return[Bt(t,i+(t[e]||"<?>")+(r===2?"</svg>":r===3?"</math>":"")),n]},Se=class t{constructor({strings:r,_$litType$:e},n){let s;this.parts=[];let i=0,o=0,d=r.length-1,l=this.parts,[g,_]=Ut(r,e);if(this.el=t.createElement(g,n),le.currentNode=this.el.content,e===2||e===3){let h=this.el.content.firstChild;h.replaceWith(...h.childNodes)}for(;(s=le.nextNode())!==null&&l.length<d;){if(s.nodeType===1){if(s.hasAttributes())for(let h of s.getAttributeNames())if(h.endsWith(nt)){let x=_[o++],C=s.getAttribute(h).split(G),A=/([.?@])?(.*)/.exec(x);l.push({type:1,index:i,name:A[2],strings:C,ctor:A[1]==="."?Ie:A[1]==="?"?Me:A[1]==="@"?Le:pe}),s.removeAttribute(h)}else h.startsWith(G)&&(l.push({type:6,index:i}),s.removeAttribute(h));if(Lt.test(s.tagName)){let h=s.textContent.split(G),x=h.length-1;if(x>0){s.textContent=je?je.emptyScript:"";for(let C=0;C<x;C++)s.append(h[C],Ae()),le.nextNode(),l.push({type:2,index:++i});s.append(h[x],Ae())}}}else if(s.nodeType===8)if(s.data===st)l.push({type:2,index:i});else{let h=-1;for(;(h=s.data.indexOf(G,h+1))!==-1;)l.push({type:7,index:i}),h+=G.length-1}i++}}static createElement(r,e){let n=ce.createElement("template");return n.innerHTML=r,n}};function de(t,r,e=t,n){if(r===j)return r;let s=n!==void 0?e._$Co?.[n]:e._$Cl,i=Re(r)?void 0:r._$litDirective$;return s?.constructor!==i&&(s?._$AO?.(!1),i===void 0?s=void 0:(s=new i(t),s._$AT(t,e,n)),n!==void 0?(e._$Co??=[])[n]=s:e._$Cl=s),s!==void 0&&(r=de(t,s._$AS(t,r.values),s,n)),r}var De=class{constructor(r,e){this._$AV=[],this._$AN=void 0,this._$AD=r,this._$AM=e}get parentNode(){return this._$AM.parentNode}get _$AU(){return this._$AM._$AU}u(r){let{el:{content:e},parts:n}=this._$AD,s=(r?.creationScope??ce).importNode(e,!0);le.currentNode=s;let i=le.nextNode(),o=0,d=0,l=n[0];for(;l!==void 0;){if(o===l.index){let g;l.type===2?g=new he(i,i.nextSibling,this,r):l.type===1?g=new l.ctor(i,l.name,l.strings,this,r):l.type===6&&(g=new Be(i,this,r)),this._$AV.push(g),l=n[++d]}o!==l?.index&&(i=le.nextNode(),o++)}return le.currentNode=ce,s}p(r){let e=0;for(let n of this._$AV)n!==void 0&&(n.strings!==void 0?(n._$AI(r,n,e),e+=n.strings.length-2):n._$AI(r[e])),e++}},he=class t{get _$AU(){return this._$AM?._$AU??this._$Cv}constructor(r,e,n,s){this.type=2,this._$AH=c,this._$AN=void 0,this._$AA=r,this._$AB=e,this._$AM=n,this.options=s,this._$Cv=s?.isConnected??!0}get parentNode(){let r=this._$AA.parentNode,e=this._$AM;return e!==void 0&&r?.nodeType===11&&(r=e.parentNode),r}get startNode(){return this._$AA}get endNode(){return this._$AB}_$AI(r,e=this){r=de(this,r,e),Re(r)?r===c||r==null||r===""?(this._$AH!==c&&this._$AR(),this._$AH=c):r!==this._$AH&&r!==j&&this._(r):r._$litType$!==void 0?this.$(r):r.nodeType!==void 0?this.T(r):Mt(r)?this.k(r):this._(r)}O(r){return this._$AA.parentNode.insertBefore(r,this._$AB)}T(r){this._$AH!==r&&(this._$AR(),this._$AH=this.O(r))}_(r){this._$AH!==c&&Re(this._$AH)?this._$AA.nextSibling.data=r:this.T(ce.createTextNode(r)),this._$AH=r}$(r){let{values:e,_$litType$:n}=r,s=typeof n=="number"?this._$AC(r):(n.el===void 0&&(n.el=Se.createElement(Bt(n.h,n.h[0]),this.options)),n);if(this._$AH?._$AD===s)this._$AH.p(e);else{let i=new De(s,this),o=i.u(this.options);i.p(e),this.T(o),this._$AH=i}}_$AC(r){let e=It.get(r.strings);return e===void 0&&It.set(r.strings,e=new Se(r)),e}k(r){it(this._$AH)||(this._$AH=[],this._$AR());let e=this._$AH,n,s=0;for(let i of r)s===e.length?e.push(n=new t(this.O(Ae()),this.O(Ae()),this,this.options)):n=e[s],n._$AI(i),s++;s<e.length&&(this._$AR(n&&n._$AB.nextSibling,s),e.length=s)}_$AR(r=this._$AA.nextSibling,e){for(this._$AP?.(!1,!0,e);r!==this._$AB;){let n=Ot(r).nextSibling;Ot(r).remove(),r=n}}setConnected(r){this._$AM===void 0&&(this._$Cv=r,this._$AP?.(r))}},pe=class{get tagName(){return this.element.tagName}get _$AU(){return this._$AM._$AU}constructor(r,e,n,s,i){this.type=1,this._$AH=c,this._$AN=void 0,this.element=r,this.name=e,this._$AM=s,this.options=i,n.length>2||n[0]!==""||n[1]!==""?(this._$AH=Array(n.length-1).fill(new String),this.strings=n):this._$AH=c}_$AI(r,e=this,n,s){let i=this.strings,o=!1;if(i===void 0)r=de(this,r,e,0),o=!Re(r)||r!==this._$AH&&r!==j,o&&(this._$AH=r);else{let d=r,l,g;for(r=i[0],l=0;l<i.length-1;l++)g=de(this,d[n+l],e,l),g===j&&(g=this._$AH[l]),o||=!Re(g)||g!==this._$AH[l],g===c?r=c:r!==c&&(r+=(g??"")+i[l+1]),this._$AH[l]=g}o&&!s&&this.j(r)}j(r){r===c?this.element.removeAttribute(this.name):this.element.setAttribute(this.name,r??"")}},Ie=class extends pe{constructor(){super(...arguments),this.type=3}j(r){this.element[this.name]=r===c?void 0:r}},Me=class extends pe{constructor(){super(...arguments),this.type=4}j(r){this.element.toggleAttribute(this.name,!!r&&r!==c)}},Le=class extends pe{constructor(r,e,n,s,i){super(r,e,n,s,i),this.type=5}_$AI(r,e=this){if((r=de(this,r,e,0)??c)===j)return;let n=this._$AH,s=r===c&&n!==c||r.capture!==n.capture||r.once!==n.once||r.passive!==n.passive,i=r!==c&&(n===c||s);s&&this.element.removeEventListener(this.name,this,n),i&&this.element.addEventListener(this.name,this,r),this._$AH=r}handleEvent(r){typeof this._$AH=="function"?this._$AH.call(this.options?.host??this.element,r):this._$AH.handleEvent(r)}},Be=class{constructor(r,e,n){this.element=r,this.type=6,this._$AN=void 0,this._$AM=e,this.options=n}get _$AU(){return this._$AM._$AU}_$AI(r){de(this,r)}},qt={M:nt,P:G,A:st,C:1,L:Ut,R:De,D:Mt,V:de,I:he,H:pe,N:Me,U:Le,B:Ie,F:Be},nn=rt.litHtmlPolyfillSupport;nn?.(Se,he),(rt.litHtmlVersions??=[]).push("3.3.3");var Ht=(t,r,e)=>{let n=e?.renderBefore??r,s=n._$litPart$;if(s===void 0){let i=e?.renderBefore??null;n._$litPart$=s=new he(r.insertBefore(Ae(),i),i,void 0,e??{})}return s._$AI(t),s};var lt=globalThis,b=class extends W{constructor(){super(...arguments),this.renderOptions={host:this},this._$Do=void 0}createRenderRoot(){let r=super.createRenderRoot();return this.renderOptions.renderBefore??=r.firstChild,r}update(r){let e=this.render();this.hasUpdated||(this.renderOptions.isConnected=this.isConnected),super.update(r),this._$Do=Ht(e,this.renderRoot,this.renderOptions)}connectedCallback(){super.connectedCallback(),this._$Do?.setConnected(!0)}disconnectedCallback(){super.disconnectedCallback(),this._$Do?.setConnected(!1)}render(){return j}};b._$litElement$=!0,b.finalized=!0,lt.litElementHydrateSupport?.({LitElement:b});var sn=lt.litElementPolyfillSupport;sn?.({LitElement:b});(lt.litElementVersions??=[]).push("4.2.2");var w=t=>(r,e)=>{e!==void 0?e.addInitializer(()=>{customElements.define(t,r)}):customElements.define(t,r)};var on={attribute:!0,type:String,converter:ke,reflect:!1,hasChanged:Ne},an=(t=on,r,e)=>{let{kind:n,metadata:s}=e,i=globalThis.litPropertyMetadata.get(s);if(i===void 0&&globalThis.litPropertyMetadata.set(s,i=new Map),n==="setter"&&((t=Object.create(t)).wrapped=!0),i.set(e.name,t),n==="accessor"){let{name:o}=e;return{set(d){let l=r.get.call(this);r.set.call(this,d),this.requestUpdate(o,l,t,!0,d)},init(d){return d!==void 0&&this.C(o,void 0,t,d),d}}}if(n==="setter"){let{name:o}=e;return function(d){let l=this[o];r.call(this,d),this.requestUpdate(o,l,t,!0,d)}}throw Error("Unsupported decorator location: "+n)};function f(t){return(r,e)=>typeof e=="object"?an(t,r,e):((n,s,i)=>{let o=s.hasOwnProperty(i);return s.constructor.createProperty(i,n),o?Object.getOwnPropertyDescriptor(s,i):void 0})(t,r,e)}function v(t){return f({...t,state:!0,attribute:!1})}var ue=(t,r,e)=>(e.configurable=!0,e.enumerable=!0,Reflect.decorate&&typeof r!="object"&&Object.defineProperty(t,r,e),e);function zt(t,r){return(e,n,s)=>{let i=o=>o.renderRoot?.querySelector(t)??null;if(r){let{get:o,set:d}=typeof n=="object"?e:s??(()=>{let l=Symbol();return{get(){return this[l]},set(g){this[l]=g}}})();return ue(e,n,{get(){let l=o.call(this);return l===void 0&&(l=i(this),(l!==null||this.hasUpdated)&&d.call(this,l)),l}})}return ue(e,n,{get(){return i(this)}})}}var $=y`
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
`,Z=y`
  .caps {
    font-size: var(--text-section-label-size);
    font-weight: var(--text-section-label-weight);
    letter-spacing: var(--text-section-label-tracking);
    color: var(--ink-subtle);
  }
`;var me=class extends b{constructor(){super(...arguments);this.text="";this.onSidebar=!1}render(){return a`<h2 class="caps">${this.text.toUpperCase()}</h2>`}};me.styles=[$,Z,y`
      h2 { margin: 0; }
      :host([on-sidebar]) .caps { color: var(--ink-subtle-on-sidebar); }
    `],p([f()],me.prototype,"text",2),p([f({type:Boolean,reflect:!0,attribute:"on-sidebar"})],me.prototype,"onSidebar",2),me=p([w("erpl-section-label")],me);var ee=class extends Event{constructor(r,e,n,s){super("context-request",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e,this.callback=n,this.subscribe=s??!1}};var ge=class{constructor(r,e,n,s){if(this.subscribe=!1,this.provided=!1,this.value=void 0,this.t=(i,o)=>{this.unsubscribe&&(this.unsubscribe!==o&&(this.provided=!1,this.unsubscribe()),this.subscribe||this.unsubscribe()),this.value=i,this.host.requestUpdate(),this.provided&&!this.subscribe||(this.provided=!0,this.callback&&this.callback(i,o)),this.unsubscribe=o},this.host=r,e.context!==void 0){let i=e;this.context=i.context,this.callback=i.callback,this.subscribe=i.subscribe??!1}else this.context=e,this.callback=n,this.subscribe=s??!1;this.host.addController(this)}hostConnected(){this.dispatchRequest()}hostDisconnected(){this.unsubscribe&&(this.unsubscribe(),this.unsubscribe=void 0)}dispatchRequest(){this.host.dispatchEvent(new ee(this.context,this.host,this.t,this.subscribe))}};var Ue=class{get value(){return this.o}set value(r){this.setValue(r)}setValue(r,e=!1){let n=e||!Object.is(r,this.o);this.o=r,n&&this.updateObservers()}constructor(r){this.subscriptions=new Map,this.updateObservers=()=>{for(let[e,{disposer:n}]of this.subscriptions)e(this.o,n)},r!==void 0&&(this.value=r)}addCallback(r,e,n){if(!n)return void r(this.value);this.subscriptions.has(r)||this.subscriptions.set(r,{disposer:()=>{this.subscriptions.delete(r)},consumerHost:e});let{disposer:s}=this.subscriptions.get(r);r(this.value,s)}clearCallbacks(){this.subscriptions.clear()}};var ct=class extends Event{constructor(r,e){super("context-provider",{bubbles:!0,composed:!0}),this.context=r,this.contextTarget=e}},fe=class extends Ue{constructor(r,e,n){super(e.context!==void 0?e.initialValue:n),this.onContextRequest=s=>{if(s.context!==this.context)return;let i=s.contextTarget??s.composedPath()[0];i!==this.host&&(s.stopPropagation(),this.addCallback(s.callback,i,s.subscribe))},this.onProviderRequest=s=>{if(s.context!==this.context||(s.contextTarget??s.composedPath()[0])===this.host)return;let i=new Set;for(let[o,{consumerHost:d}]of this.subscriptions)i.has(o)||(i.add(o),d.dispatchEvent(new ee(this.context,d,o,!0)));s.stopPropagation()},this.host=r,e.context!==void 0?this.context=e.context:this.context=e,this.attachListeners(),this.host.addController?.(this)}attachListeners(){this.host.addEventListener("context-request",this.onContextRequest),this.host.addEventListener("context-provider",this.onProviderRequest)}hostConnected(){this.host.dispatchEvent(new ct(this.context,this.host))}};function dt({context:t}){return(r,e)=>{let n=new WeakMap;if(typeof e=="object")return{get(){return r.get.call(this)},set(s){return n.get(this).setValue(s),r.set.call(this,s)},init(s){return n.set(this,new fe(this,{context:t,initialValue:s})),s}};{r.constructor.addInitializer((o=>{n.set(o,new fe(o,{context:t}))}));let s=Object.getOwnPropertyDescriptor(r,e),i;if(s===void 0){let o=new WeakMap;i={get(){return o.get(this)},set(d){n.get(this).setValue(d),o.set(this,d)},configurable:!0,enumerable:!0}}else{let o=s.set;i={...s,set(d){n.get(this).setValue(d),o?.call(this,d)}}}return void Object.defineProperty(r,e,i)}}}function R({context:t,subscribe:r}){return(e,n)=>{typeof n=="object"?n.addInitializer((function(){new ge(this,{context:t,callback:s=>{e.set.call(this,s)},subscribe:r})})):e.constructor.addInitializer((s=>{new ge(s,{context:t,callback:i=>{s[n]=i},subscribe:r})}))}}var te=["used-by","depends-on","downstream","drivers"],pt={name:"discover"};function cn(t){let[r="",e=""]=t.split("?",2),n=new URLSearchParams(e),s;try{s=r.split("/").filter(Boolean).map(decodeURIComponent)}catch{return pt}let[i,o,d]=s;if(s.length===0){let l=n.get("domain");return l?{name:"discover",domain:l}:pt}if(i==="admin"&&s.length===2&&(o==="sync"||o==="feed"))return{name:o};if(i==="curate"&&o&&s.length===2)return{name:"curate",id:o};if(i==="entity"&&o&&s.length===2)return{name:"entity",id:o};if(i==="entity"&&o&&s.length===3&&d==="relate"){let l=te.find(g=>g===n.get("lens"));return l?{name:"relate",id:o,lens:l}:{name:"relate",id:o}}return pt}function D(t){switch(t.name){case"discover":return t.domain?`/?${new URLSearchParams({domain:t.domain})}`:"/";case"entity":return`/entity/${encodeURIComponent(t.id)}`;case"relate":return`/entity/${encodeURIComponent(t.id)}/relate${t.lens?`?lens=${t.lens}`:""}`;case"curate":return`/curate/${encodeURIComponent(t.id)}`;case"sync":return"/admin/sync";case"feed":return"/admin/feed"}}var qe=class{constructor(r=window){this.win=r;this.listeners=new Set;this.onPopState=()=>this.show(this.address());this.current=this.address(),r.addEventListener("popstate",this.onPopState)}get route(){return this.current}navigate(r,{replace:e=!1}={}){this.win.history[e?"replaceState":"pushState"](null,"",D(r)),this.show(r)}subscribe(r){return this.listeners.add(r),()=>this.listeners.delete(r)}dispose(){this.win.removeEventListener("popstate",this.onPopState),this.listeners.clear()}address(){return cn(this.win.location.pathname+this.win.location.search)}show(r){this.current=r;for(let e of this.listeners)e(r)}};var ut="erpl-navigate";function z(t,r){t.dispatchEvent(new CustomEvent(ut,{detail:{route:r},bubbles:!0,composed:!0}))}function I(t,r,e){r.button!==0||r.metaKey||r.ctrlKey||r.shiftKey||r.altKey||(r.preventDefault(),z(t,e))}var k=Symbol.for("erpl-adt-transport");var dn=["ABAP","DDIC","CDS","BW"],pn=t=>a`<svg class="icon" viewBox="0 0 16 16" aria-hidden="true">${at`<path d=${t} />`}</svg>`,mt={discover:"M7 2.5a4.5 4.5 0 1 1 0 9a4.5 4.5 0 0 1 0-9M10.3 10.3L14 14",sync:"M13.5 8a5.5 5.5 0 0 1-9.6 3.7M2.5 8a5.5 5.5 0 0 1 9.6-3.7M12.5 1.5v3h-3M3.5 14.5v-3h3",feed:"M8 10V2.5M5 5l3-3l3 3M2.5 10v3.5h11V10"},F=class extends b{constructor(){super(...arguments);this.route={name:"discover"};this.failure=""}updated(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.stats=void 0,this.types=void 0,this.failure="",!!e)try{let[n,s]=await Promise.all([e.stats(),e.objectTypes()]);if(e!==this.transport)return;this.stats=n,this.types=s}catch(n){if(e!==this.transport)return;this.failure=n instanceof Error?n.message:String(n)}}render(){let{route:e,stats:n}=this;return a`<div class="brand">
        <svg class="mark" viewBox="0 0 16 16" aria-hidden="true">
          ${at`<rect width="16" height="16" rx="4" /><path d="M4 5h8M4 8h8M4 11h5" />`}
        </svg>
        erpl-adt catalog
      </div>
      <nav>
        <section>
          <erpl-section-label on-sidebar text="Navigate"></erpl-section-label>
          ${this.link({name:"discover"},"Discover",{icon:mt.discover,current:e.name==="entity"||e.name==="discover"&&!e.domain,count:n?.entityCount})}
          ${this.link({name:"sync"},"Sync status",{icon:mt.sync,current:e.name==="sync",extra:this.alert()})}
          ${this.link({name:"feed"},"Export",{icon:mt.feed,current:e.name==="feed"})}
        </section>
        <section>
          <erpl-section-label on-sidebar text="Domains"></erpl-section-label>
          ${dn.map(s=>{let i=this.count(s);return this.link({name:"discover",domain:s},s,{current:e.name==="discover"&&e.domain===s,count:i,empty:i===0})})}
        </section>
      </nav>
      ${this.footer()}`}count(e){return this.types?.filter(n=>n.domain===e).reduce((n,s)=>n+s.count,0)}link(e,n,s){return a`<a
      href=${D(e)}
      class=${s.empty?"empty":""}
      aria-current=${s.current?"page":c}
      @click=${i=>I(this,i,e)}
    >
      ${s.icon?pn(s.icon):c}
      <span class="label">${n}</span>
      ${s.count===void 0?c:a`<span class="count">${s.count}</span>`}
      ${s.extra??c}
    </a>`}alert(){let e=this.stats?.cacheLastRun?.status;if(!e||e==="ok")return c;let n=`Last sync ${e}`;return a`<span class="alert" role="img" aria-label=${n} title=${n}></span>`}footer(){if(this.failure)return a`<footer title=${this.failure}>Catalog unavailable</footer>`;if(!this.stats)return c;let{schemaVersion:e,cacheSyncedAt:n}=this.stats,s=[e?`schema v${e}`:"",n?`synced ${n.slice(11,16)}`:""].filter(Boolean);return s.length===0?c:a`<footer title=${n??c}>${s.join(" · ")}</footer>`}};F.styles=[$,y`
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
    `],p([R({context:k,subscribe:!0}),f({attribute:!1})],F.prototype,"transport",2),p([f({attribute:!1})],F.prototype,"route",2),p([v()],F.prototype,"stats",2),p([v()],F.prototype,"types",2),p([v()],F.prototype,"failure",2),F=p([w("erpl-sidebar")],F);var Y={ATTRIBUTE:1,CHILD:2,PROPERTY:3,BOOLEAN_ATTRIBUTE:4,EVENT:5,ELEMENT:6},ve=t=>(...r)=>({_$litDirective$:t,values:r}),re=class{constructor(r){}get _$AU(){return this._$AM._$AU}_$AT(r,e,n){this._$Ct=r,this._$AM=e,this._$Ci=n}_$AS(r,e){return this.update(r,e)}update(r,e){return this.render(...e)}};var{I:un}=qt,Ft=t=>t;var Kt=t=>t.strings===void 0,Jt=()=>document.createComment(""),be=(t,r,e)=>{let n=t._$AA.parentNode,s=r===void 0?t._$AB:r._$AA;if(e===void 0){let i=n.insertBefore(Jt(),s),o=n.insertBefore(Jt(),s);e=new un(i,o,t,t.options)}else{let i=e._$AB.nextSibling,o=e._$AM,d=o!==t;if(d){let l;e._$AQ?.(t),e._$AM=t,e._$AP!==void 0&&(l=t._$AU)!==o._$AU&&e._$AP(l)}if(i!==s||d){let l=e._$AA;for(;l!==i;){let g=Ft(l).nextSibling;Ft(n).insertBefore(l,s),l=g}}}return e},ne=(t,r,e=t)=>(t._$AI(r,e),t),mn={},ye=(t,r=mn)=>t._$AH=r,Vt=t=>t._$AH,He=t=>{t._$AR(),t._$AA.remove()};var ht=ve(class extends re{constructor(t){if(super(t),t.type!==Y.PROPERTY&&t.type!==Y.ATTRIBUTE&&t.type!==Y.BOOLEAN_ATTRIBUTE)throw Error("The `live` directive is not allowed on child or event bindings");if(!Kt(t))throw Error("`live` bindings can only contain a single expression")}render(t){return t}update(t,[r]){if(r===j||r===c)return r;let e=t.element,n=t.name;if(t.type===Y.PROPERTY){if(r===e[n])return j}else if(t.type===Y.BOOLEAN_ATTRIBUTE){if(!!r===e.hasAttribute(n))return j}else if(t.type===Y.ATTRIBUTE&&e.getAttribute(n)===r+"")return j;return ye(t),r}});var se=class extends b{constructor(){super(...arguments);this.title="";this.subtitle="";this.entity=!1}render(){return a`<div class="header" title="">
      <div class="main">
        <div class="line"><h1>${this.title}</h1><slot name="pill"></slot></div>
        ${this.subtitle?a`<div class="meta">${this.subtitle}</div>`:c}
      </div>
      <slot name="actions"></slot>
    </div>`}};se.styles=[$,y`
      .header { display: flex; align-items: flex-start; gap: var(--space-xs); }
      .main { flex: 1; min-width: 0; }
      .line { display: flex; flex-wrap: wrap; align-items: center; gap: var(--space-xxs) var(--space-sm); }
      h1 { font-size: var(--text-page-title-size); font-weight: var(--text-page-title-weight); overflow-wrap: anywhere; }
      :host([entity]) h1 { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
    `],p([f()],se.prototype,"title",2),p([f()],se.prototype,"subtitle",2),p([f({type:Boolean,reflect:!0})],se.prototype,"entity",2),se=p([w("erpl-page-header")],se);var xe=class extends b{constructor(){super(...arguments);this.kind="neutral"}render(){return a`<span class="dot"></span><slot></slot>`}};xe.styles=[$,y`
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
    `],p([f({reflect:!0})],xe.prototype,"kind",2),xe=p([w("erpl-pill")],xe);var gt=["Public","Internal","Confidential"],hn=["definition","owner","lob","confidentiality"],gn=t=>gt.find(r=>r.toLowerCase()===t.toLowerCase())??t,fn=t=>({definition:t.bizDefinition??"",owner:t.bizOwner??"",lob:t.bizLob??"",confidentiality:gn(t.bizConfidentiality??"")}),Wt=t=>t instanceof Error?t.message:String(t),B=class extends b{constructor(){super(...arguments);this.entityId="";this.initial={definition:"",owner:"",lob:"",confidentiality:""};this.draft=this.initial;this.saving=!1;this.error=""}willUpdate(e){(e.has("transport")||e.has("entityId"))&&this.load()}updated(){let e=this.renderRoot.querySelector("select");e&&(e.value=this.draft.confidentiality)}async load(){let{transport:e,entityId:n}=this;if(this.entity=void 0,this.saving=!1,this.error="",!e||!n)return;let s=()=>e===this.transport&&n===this.entityId;try{let i=await e.getEntity(n);if(!s())return;i&&(this.initial=this.draft=fn(i)),this.entity=i}catch(i){s()&&(this.error=Wt(i))}}changes(){let e={};for(let n of hn){let s=this.draft[n].trim();s!==this.initial[n].trim()&&(e[n]=s)}return e}back(){z(this,{name:"entity",id:this.entityId})}async save(e){e.preventDefault();let{transport:n,entityId:s}=this,i=this.changes();if(!(!n||this.saving||Object.keys(i).length===0)){this.saving=!0,this.error="";try{await n.annotate(s,i),s===this.entityId&&this.back()}catch(o){s===this.entityId&&(this.error=`Save failed: ${Wt(o)}`)}finally{s===this.entityId&&(this.saving=!1)}}}edit(e){return n=>{this.draft={...this.draft,[e]:n.target.value}}}line(e,n){return a`<div>
      <label for=${e}>${n}</label>
      <input id=${e} name=${e} autocomplete="off" .value=${ht(this.draft[e])} @input=${this.edit(e)} />
    </div>`}renderSelect(){let e=this.initial.confidentiality,n=["",...gt,...e&&!gt.includes(e)?[e]:[]];return a`<div>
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
            .value=${ht(this.draft.definition)}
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
    `}};B.styles=[$,y`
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
    `],p([f({attribute:"entity-id"})],B.prototype,"entityId",2),p([R({context:k,subscribe:!0}),f({attribute:!1})],B.prototype,"transport",2),p([v()],B.prototype,"entity",2),p([v()],B.prototype,"initial",2),p([v()],B.prototype,"draft",2),p([v()],B.prototype,"saving",2),p([v()],B.prototype,"error",2),B=p([w("erpl-curate")],B);var ze=ve(class extends re{constructor(){super(...arguments),this.key=c}render(t,r){return this.key=t,r}update(t,[r,e]){return r!==this.key&&(ye(t),this.key=r),e}});var Gt=(t,r,e)=>{let n=new Map;for(let s=r;s<=e;s++)n.set(t[s],s);return n},Yt=ve(class extends re{constructor(t){if(super(t),t.type!==Y.CHILD)throw Error("repeat() can only be used in text expressions")}dt(t,r,e){let n;e===void 0?e=r:r!==void 0&&(n=r);let s=[],i=[],o=0;for(let d of t)s[o]=n?n(d,o):o,i[o]=e(d,o),o++;return{values:i,keys:s}}render(t,r,e){return this.dt(t,r,e).values}update(t,[r,e,n]){let s=Vt(t),{values:i,keys:o}=this.dt(r,e,n);if(!Array.isArray(s))return this.ut=o,i;let d=this.ut??=[],l=[],g,_,h=0,x=s.length-1,C=0,A=i.length-1;for(;h<=x&&C<=A;)if(s[h]===null)h++;else if(s[x]===null)x--;else if(d[h]===o[C])l[C]=ne(s[h],i[C]),h++,C++;else if(d[x]===o[A])l[A]=ne(s[x],i[A]),x--,A--;else if(d[h]===o[A])l[A]=ne(s[h],i[A]),be(t,l[A+1],s[h]),h++,A--;else if(d[x]===o[C])l[C]=ne(s[x],i[C]),be(t,s[h],s[x]),x--,C++;else if(g===void 0&&(g=Gt(o,C,A),_=Gt(d,h,x)),g.has(d[h]))if(g.has(d[x])){let V=_.get(o[C]),Xe=V!==void 0?s[V]:null;if(Xe===null){let _t=be(t,s[h]);ne(_t,i[C]),l[C]=_t}else l[C]=ne(Xe,i[C]),be(t,s[h],Xe),s[V]=null;C++}else He(s[x]),x--;else He(s[h]),h++;for(;C<=A;){let V=be(t,l[A+1]);ne(V,i[C]),l[C++]=V}for(;h<=x;){let V=s[h++];V!==null&&He(V)}return this.ut=o,ye(t,l),j}});var J=class extends b{constructor(){super(...arguments);this.rows=[];this.emptyText="";this.open=new Set}toggle(e){let n=new Set(this.open);n.delete(e)||n.add(e),this.open=n}cells(e,n=""){return e.map((s,i)=>a`<div class="cell ${n}" style="flex-grow:${this.columns?.[i]??1}">${s}</div>`)}renderRow(e,n,s){let i=e.detail!==void 0&&e.detail!==null,o=i&&this.open.has(n),d=i?()=>this.toggle(n):e.onClick,l=g=>{g.target!==g.currentTarget||g.key!=="Enter"&&g.key!==" "||(g.preventDefault(),d?.())};return a`<div class="item">
      <div
        class="line row"
        role=${d?"button":c}
        tabindex=${d?"0":c}
        aria-expanded=${i?String(o):c}
        @click=${d??c}
        @keydown=${d?l:c}
      >
        ${s?a`<span class="chevron" aria-hidden="true">${i?o?"▾":"▸":""}</span>`:c}
        ${this.cells(e.cells)}
      </div>
      ${o?a`<div class="detail">${e.detail}</div>`:c}
    </div>`}render(){let e=this.rows.some(n=>n.detail!==void 0&&n.detail!==null);return a`
      ${this.header?a`<div class="line head">
            ${e?a`<span class="chevron"></span>`:c}
            ${this.cells(this.header.map(n=>n.toUpperCase()),"caps")}
          </div>`:c}
      ${Yt(this.rows,(n,s)=>n.id??`#${s}`,(n,s)=>this.renderRow(n,n.id??`#${s}`,e))}
      ${this.rows.length===0&&this.emptyText?a`<div class="empty">${this.emptyText}</div>`:c}
    `}};J.styles=[$,Z,y`
      .line { display: flex; align-items: center; gap: var(--space-sm); min-height: 30px; padding: 5px 0; }
      .cell { flex-basis: 0; min-width: 0; overflow-wrap: anywhere; }
      .chevron { width: 12px; flex: none; color: var(--ink-subtle); }
      .head { border-bottom: 1px solid var(--line); }
      .item + .item { border-top: 1px solid var(--line); }
      .row[tabindex] { cursor: pointer; }
      .row[tabindex]:hover { background: var(--inset-bg); }
      .detail { background: var(--inset-bg); padding: var(--space-xs) var(--space-sm) var(--space-xs) 24px; }
      .empty { padding: var(--space-xs) 0; color: var(--ink-subtle); }
    `],p([f({attribute:!1})],J.prototype,"header",2),p([f({attribute:!1})],J.prototype,"rows",2),p([f({attribute:!1})],J.prototype,"columns",2),p([f({attribute:"empty-text"})],J.prototype,"emptyText",2),p([v()],J.prototype,"open",2),J=p([w("erpl-divided-table")],J);var we=class extends b{constructor(){super(...arguments);this.entries=[]}render(){return a`<dl>
      ${this.entries.map(e=>a`<dt class="muted">${e.label}</dt><dd class=${e.mono?"mono":""}>${e.value??""}</dd>`)}
    </dl>`}};we.styles=[$,y`
      dl { display: grid; grid-template-columns: var(--kv-key-width, 160px) minmax(0, 1fr); margin: 0; }
      dt, dd { margin: 0; padding: 3px 0; overflow-wrap: anywhere; }
    `],p([f({attribute:!1})],we.prototype,"entries",2),we=p([w("erpl-kv-table")],we);function Fe(t,r){return t===null?null:t?r?`Yes (${r})`:"Yes":"No"}function ft(t){return t.constant!==null?`constant '${t.constant}'`:t.source??(t.isNull?"null":"")}function Qt(t){let r=Array.from({length:Math.max(t.leftFields.length,t.rightFields.length)},(n,s)=>`${t.leftFields[s]??"?"} = ${t.rightFields[s]??"?"}`).join(", "),e=Object.entries(t.properties).map(([n,s])=>`${n} ${s}`);return[r,...e].filter(Boolean).join(" · ")}function vt(t,r){return t?r?a`${t} (${r})`:t:null}function Xt(t,r){return[t.formula,t.constant!==null?`constant '${t.constant}'`:null,t.lookupObject!==null?a`${["lookup",t.lookupType].filter(Boolean).join(" ")} ${r(t.lookupObject)}`:null,[t.routineClass,t.routineMethod].filter(Boolean).join("=>")].filter(Boolean).map((n,s)=>a`${s?" · ":""}${n}`)}function Zt(t){return[t.kind,[t.className,t.method].filter(Boolean).join("=>"),t.field].filter(Boolean).join(" · ")}var Je=()=>({refs:new Map,inputs:new Map});async function er(t){let r=await t(),e=[...r.edges];for(;r.nextCursor!==null;)r=await t(r.nextCursor),e.push(...r.edges);return e}async function tr(t,r){let e=Je(),{id:n,bw:s}=r;if(!s||!(s.infoObject||s.hcpr||s.trfn))return e;let i=async()=>{let d=await er(l=>t.edgesFrom(n,{maxResults:500,cursor:l}));for(let l of d)l.resolution==="resolved"&&l.toTechnicalName&&e.refs.set(l.toTechnicalName,l.toId)},o=async()=>{let d=await er(l=>t.whereUsed(n,{maxResults:500,cursor:l}));for(let l of d)l.kind==="hcpr_input"&&l.fromTechnicalName&&e.inputs.set(l.fromTechnicalName,l.fromId)};return await Promise.allSettled([i(),s.hcpr?o():Promise.resolve()]),e}var vn=200,bn={NAV:"navigation",DIS:"display"},bt=t=>t.filter(r=>r.value!==null&&r.value!==void 0&&r.value!==""),K=class extends b{constructor(){super(...arguments);this.references=Je();this.filter="";this.showUnread=!1}willUpdate(e){e.has("entity")&&(this.filter="",this.showUnread=!1),(e.has("entity")||e.has("transport"))&&this.resolve()}async resolve(){let{entity:e,transport:n}=this;if(this.references=Je(),!e||!n)return;let s=await tr(n,e);e===this.entity&&n===this.transport&&(this.references=s)}name(e,n=this.references.refs){if(!e)return e;let s=n.get(e);if(!s)return e;let i={name:"entity",id:s};return a`<a href=${D(i)} @click=${o=>I(this,o,i)}>${e}</a>`}block(e,n,s){return a`<section data-block=${e}>
      <erpl-section-label .text=${n}></erpl-section-label>
      ${s}
    </section>`}unread(e){if(e.schemaComplete)return c;let n=Math.max(e.unknownPartsTotal,e.unknownParts.length),s=n?`${n} ${n===1?"part":"parts"} not read`:"Some parts not read",i=n-e.unknownParts.length;return a`<div class="unread" data-block="unread">
      <button
        type="button"
        aria-expanded=${String(this.showUnread)}
        title="Parts of the definition this erpl-adt version does not know"
        @click=${()=>this.showUnread=!this.showUnread}
      >${s} ${this.showUnread?"▾":"▸"}</button>
      ${this.showUnread?a`<ul class="mono">${e.unknownParts.map(o=>a`<li>${o}</li>`)}</ul>
            ${i>0?a`<p class="meta">… and ${i} more</p>`:c}`:c}
    </div>`}infoObject(e){let n=e.stockCoverage,s=[e.textsLanguageDependent?"language-dependent":"",e.textsTimeDependent?"time-dependent":""].filter(Boolean).join(", "),i=(g,_)=>({label:g,value:_&&this.name(_),mono:!0}),o=e.exceptionAggregation?{label:"Exception aggregation",value:e.exceptionRefIobj?a`${e.exceptionAggregation} by ${this.name(e.exceptionRefIobj)}`:e.exceptionAggregation}:i("Reference characteristic",e.exceptionRefIobj),d=bt([{label:"Type",value:e.iobjType},{label:"Aggregation",value:e.aggregation},o,i("Unit",e.unitIobj),{label:"Fixed unit",value:e.fixedUnit},{label:"Fixed currency",value:e.fixedCurrency},{label:"Decimals",value:e.decimals},{label:"Non-cumulative",value:e.isNonCumulative?"Yes":null},i("Inflow",e.inflowIobj),i("Outflow",e.outflowIobj),i("Value change",e.valueChangeIobj),{label:"Stock coverage periods",value:n?.periods},{label:"Stock coverage calculation",value:n?.calculationType},i("Stock key figure",n?.stockKeyfigure??null),i("Demand key figure",n?.demandKeyfigure??null),{label:"Time granularity",value:n?.timeGranularity},{label:"Compounded with",value:e.compounding.length?e.compounding.map((g,_)=>a`${_?", ":""}${this.name(g)}`):null,mono:!0},{label:"Master data",value:Fe(e.hasMasterData)},{label:"Texts",value:Fe(e.hasTexts,s)},{label:"Hierarchies",value:Fe(e.hasHierarchies,e.hierarchyTimeDependency)}]),l=e.attributes.map(g=>({id:g.name,cells:[a`<span class="mono">${this.name(g.name)}</span>`,[g.type&&(bn[g.type]??g.type),g.timeDependent&&"time-dependent"].filter(Boolean).join(" · "),a`<span class="mono">${g.navName}</span>`]}));return a`
      ${this.block("iobj","InfoObject",a`<erpl-kv-table .entries=${d}></erpl-kv-table>`)}
      ${l.length?this.block("attributes","Attributes",a`<erpl-divided-table
            .header=${["Attribute","Kind","Navigation name"]}
            .rows=${l}
          ></erpl-divided-table>`):c}
    `}nodes(e){let n=[...e.nodes];for(let{node:s}of e.inputs)n.some(i=>i.name===s)||n.push({name:s,type:null,isDefault:!1,joins:[]});return n.map(s=>{let i=e.inputs.filter(o=>o.node===s.name).map(o=>({id:o.input,cells:[a`<span class="mono">${this.name(o.provider??o.input,this.references.inputs)}</span>`,o.providerType,a`<span class="mono">${o.alias}</span>`,String(e.mappings.filter(d=>d.node===s.name&&d.input===o.input).length)]}));return this.block(`node-${s.name}`,`${s.type??"node"} ${s.name}`,a`
        ${s.joins.map(o=>a`<p class="join mono">Join: ${Qt(o)}</p>`)}
        ${i.length?a`<erpl-divided-table
              .header=${["Provider","Type","Alias","Mappings"]}
              .columns=${[2,1,2,1]}
              .rows=${i}
            ></erpl-divided-table>`:c}
      `)})}mappings(e){if(!e.mappings.length)return c;let n=this.filter.trim().toLowerCase(),s=n?e.mappings.filter(l=>[l.target,ft(l),l.input,l.node].some(g=>g.toLowerCase().includes(n))):e.mappings,i=new Set(e.mappings.map(l=>l.node)).size>1,o=s.slice(0,vn).map(l=>({id:`${l.node}/${l.input}/${l.target}`,cells:[a`<span class="mono">${this.name(l.target)}</span>`,a`<span class="mono">← ${ft(l)}</span>`,a`<span class="mono muted">${l.input}</span>`,...i?[a`<span class="mono muted">${l.node}</span>`]:[]]})),d=s.length-o.length;return this.block("mappings","Mappings",a`
      <input
        type="search"
        aria-label="Filter mappings"
        placeholder="Filter ${e.mappings.length} mappings by field or input"
        .value=${this.filter}
        @input=${l=>this.filter=l.target.value}
      />
      <erpl-divided-table
        .header=${["Target","Source","Input",...i?["Node"]:[]]}
        .rows=${o}
        empty-text="No mapping matches"
      ></erpl-divided-table>
      ${d>0?a`<p class="meta">${d} more — narrow the filter.</p>`:c}
    `)}transformation(e){let n=bt([{label:"Source",value:vt(this.name(e.sourceName),e.sourceType),mono:!0},{label:"Target",value:vt(this.name(e.targetName),e.targetType),mono:!0}]),s=e.rules.map((o,d)=>({id:`rule-${d}`,cells:[a`<span class="mono">${o.targetFields.join(", ")}</span>`,a`<span class="mono">${o.sourceFields.join(", ")}</span>`,o.kind??o.ruleType,a`<span class="mono">${Xt(o,l=>this.name(l))}</span>`]})),i=e.routines.map((o,d)=>({id:`routine-${d}`,cells:[a`<span class="mono">${Zt(o)}</span>`],detail:o.source?a`<pre class="mono" style="margin:0;overflow-x:auto">${o.source}</pre>`:void 0}));return a`
      ${this.block("trfn","Transformation",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`)}
      ${s.length?this.block("rules","Rules",a`<erpl-divided-table
            .header=${["Target","Source","Rule","Formula / constant / lookup"]}
            .columns=${[2,2,1,3]}
            .rows=${s}
          ></erpl-divided-table>`):c}
      ${i.length?this.block("routines","Routines",a`<erpl-divided-table .rows=${i}></erpl-divided-table>`):c}
    `}other(e){if(e.infoObject||e.adso||e.hcpr||e.trfn)return c;let n=Object.keys(e.raw).filter(s=>s!=="schema_complete"&&!s.startsWith("unknown_parts"));return n.length?this.block("other","BW details",a`<p class="muted">
      No view for these blocks yet: ${n.join(", ")}. <span class="mono">erpl-adt catalog get</span> shows them.
    </p>`):c}render(){let e=this.entity?.bw;if(!e)return c;let n=e.adso?bt([{label:"Model type",value:e.adso.modelType},...e.adso.rows]):[];return a`
      ${this.unread(e)}
      ${e.infoObject?this.infoObject(e.infoObject):c}
      ${e.adso?this.block("settings","Settings",a`<erpl-kv-table .entries=${n}></erpl-kv-table>`):c}
      ${e.hcpr?[this.nodes(e.hcpr),this.mappings(e.hcpr)]:c}
      ${e.trfn?this.transformation(e.trfn):c}
      ${this.other(e)}
    `}};K.styles=[$,y`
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
    `],p([f({attribute:!1})],K.prototype,"entity",2),p([R({context:k,subscribe:!0}),f({attribute:!1})],K.prototype,"transport",2),p([v()],K.prototype,"references",2),p([v()],K.prototype,"filter",2),p([v()],K.prototype,"showUnread",2),K=p([w("erpl-bw-section")],K);var P=t=>typeof t=="object"&&t!==null&&!Array.isArray(t),M=t=>P(t)?t:null,S=t=>Array.isArray(t)?t.filter(P):[],u=t=>typeof t=="string"?t:null;function m(t){return typeof t=="string"?t===""?null:t:typeof t=="number"||typeof t=="boolean"?String(t):null}var Q=t=>Array.isArray(t)?t.map(m).filter(r=>r!==null):[],T=t=>typeof t=="number"?Math.trunc(t):null,O=t=>typeof t=="boolean"?t:null;function Ke(t,r){let e=s=>Date.UTC(s.getFullYear(),s.getMonth(),s.getDate()),n=Math.round((e(r)-e(t))/864e5);return n===0?"today":n===1?"yesterday":n>1&&n<=7?`${n} days ago`:new Date(e(t)).toISOString().slice(0,10)}function rr(t){return["changed","added","removed","unchanged"].filter(e=>(t[e]??0)>0).map(e=>`${t[e]} ${e}`).join(" · ")||"No changes"}var yn={uses_iobj:"uses",hcpr_input:"input",noncumulative_flow:"non-cumulative flow",trfn_lookup:"lookup"};function Ve(t){return yn[t]??t.replace(/[_-]+/g," ")}var xn=7;function sr(t){if(!t)return null;let r=new Date(t.replace(" ","T"));return Number.isNaN(r.getTime())?null:r}function ir(t,r){let e=sr(t.extractedAt);return[t.domain,t.objectType,t.technicalName,e&&`extracted ${Ke(e,r)}`].filter(Boolean).join(" · ")}function or(t,r){if(t.bw&&(!t.bw.schemaComplete||t.bw.unknownPartsTotal>0))return{kind:"warning",label:"Incomplete"};if(t.isCurated)return{kind:"success",label:"Curated"};let e=sr(t.extractedAt),n=s=>Date.UTC(s.getFullYear(),s.getMonth(),s.getDate());return e&&(n(r)-n(e))/864e5>xn?{kind:"neutral",label:"Stale"}:null}var wn=["Public","Internal","Confidential"];function $n(t){return wn.find(e=>e.toLowerCase()===t?.toLowerCase())??t}var ar=t=>t.filter(r=>!!r.value);function lr(t){return ar([{label:"Definition",value:t.bizDefinition},{label:"Owner",value:t.bizOwner},{label:"Line of business",value:t.bizLob},{label:"Confidentiality",value:$n(t.bizConfidentiality)},{label:"Curated by",value:t.bizCuratedBy},{label:"Curated at",value:t.bizCuratedAt?.slice(0,16)}])}function cr(t){if(!t.dataType)return"";let r=t.notes?.precision,e=t.length??(typeof r=="number"?r:null);return e===null?t.dataType:`${t.dataType}(${t.decimals?`${e},${t.decimals}`:e})`}function Cn(t){return P(t)?[[t.low,t.high].filter(e=>e!==void 0&&e!=="").join(" – "),t.text].filter(Boolean).join(" "):String(t)}var _n=new Set(["media_type","precision","scale","exception_aggregation","non_cumulative"]);function kn(t){return t.annotations?t.annotations.map(String):Object.entries(t.notes??{}).filter(([r,e])=>!_n.has(r)&&!(r==="info_object"&&e===t.name)).map(([r,e])=>`${r}: ${typeof e=="object"?JSON.stringify(e):e}`)}var nr=t=>t.length?a`${t.map(r=>a`<div>${r}</div>`)}`:null;function dr(t){return ar([{label:"Check table",value:t.checkTable,mono:!0},{label:"Fixed values",value:nr((t.fixedValues??[]).map(Cn))},{label:"Aggregation",value:t.aggregation},{label:"Unit",value:t.unit,mono:!0},{label:"Exception aggregation",value:t.exceptionAggregation},{label:"Non-cumulative",value:t.nonCumulative?"Yes":null},{label:"Formula",value:t.formula,mono:!0},{label:"Source expression",value:t.sourceExpression,mono:!0},{label:"Annotations",value:nr(kn(t)),mono:!0}])}var q=class extends b{constructor(){super(...arguments);this.entityId="";this.failure="";this.menuOpen=!1;this.request=0;this.onOutsideClick=e=>{let n=this.renderRoot.querySelector(".more");n&&!e.composedPath().includes(n)&&(this.menuOpen=!1)}}connectedCallback(){super.connectedCallback(),document.addEventListener("click",this.onOutsideClick)}disconnectedCallback(){document.removeEventListener("click",this.onOutsideClick),super.disconnectedCallback()}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}async load(){let e=++this.request;if(this.entity=void 0,this.failure="",this.menuOpen=!1,!(!this.transport||!this.entityId))try{let n=await this.transport.getEntity(this.entityId);e===this.request&&(this.entity=n)}catch(n){e===this.request&&(this.failure=n instanceof Error?n.message:String(n))}}closeMenu(e){e.key!=="Escape"||!this.menuOpen||(this.menuOpen=!1,this.renderRoot.querySelector(".more > button")?.focus())}menuItem(e,n){return a`<button role="menuitem" @click=${()=>{this.menuOpen=!1,z(this,n)}}>${e}</button>`}link(e,n,s=""){return a`<a class=${s} href=${D(e)}
      @click=${i=>I(this,i,e)}>${n}</a>`}renderHeader(e,n){let s=or(e,n);return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}>
        ${s?a`<erpl-pill slot="pill" kind=${s.kind}>${s.label}</erpl-pill>`:c}
        <div slot="actions" class="actions">
          ${this.link({name:"curate",id:e.id},"Curate","primary")}
          <div class="more" @keydown=${this.closeMenu}>
            <button aria-label="More actions" aria-haspopup="menu" aria-expanded=${String(this.menuOpen)}
              @click=${()=>this.menuOpen=!this.menuOpen}>…</button>
            ${this.menuOpen?a`<div role="menu">
                  ${this.menuItem("Export",{name:"feed"})}
                  ${this.menuItem("Relationships",{name:"relate",id:e.id})}
                </div>`:c}
          </div>
        </div>
      </erpl-page-header>
      <div class="subtitle mono">${ir(e,n)}</div>
    </header>`}renderContext(e){let n=lr(e);return a`<section>
      <erpl-section-label text="Business context"></erpl-section-label>
      ${n.length?a`<erpl-kv-table .entries=${n}></erpl-kv-table>`:a`<p class="muted">Not curated yet ·
            ${this.link({name:"curate",id:e.id},"Add business context")}</p>`}
    </section>`}renderFields(e){if(!e.fields.length)return c;let n=e.fields.map(s=>{let i=dr(s);return{id:s.name,cells:[a`<span class="mono">${s.name}</span>${s.isKey?a` <span class="meta">key</span>`:c}`,s.role?.replace(/_/g," ")??"",a`<span class="mono">${cr(s)}</span>`,s.description??""],detail:i.length?a`<erpl-kv-table .entries=${i}></erpl-kv-table>`:void 0}});return a`<section>
      <erpl-section-label text="Fields"></erpl-section-label>
      ${ze(e.id,a`<erpl-divided-table .header=${["Name","Role","Type","Description"]}
          .columns=${[3,2,2,4]} .rows=${n}></erpl-divided-table>`)}
    </section>`}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.failure)return a`<div class="note" role="alert">
        <p>Could not load this entity: ${this.failure}</p>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.entity;if(e===void 0)return a`<p class="note">Loading…</p>`;if(e===null)return a`<p class="note">This entity is not in the catalog.</p>`;let n=this.now??new Date;return a`<div class="page">
      ${this.renderHeader(e,n)} ${this.renderContext(e)}
      ${e.bw?a`<erpl-bw-section .entity=${e} .transport=${this.transport}></erpl-bw-section>`:c}
      ${this.renderFields(e)}
    </div>`}};q.styles=[$,y`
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
    `],p([f({attribute:"entity-id"})],q.prototype,"entityId",2),p([R({context:k,subscribe:!0}),f({attribute:!1})],q.prototype,"transport",2),p([f({attribute:!1})],q.prototype,"now",2),p([v()],q.prototype,"entity",2),p([v()],q.prototype,"failure",2),p([v()],q.prototype,"menuOpen",2),q=p([w("erpl-entity-page")],q);function pr(t){let r=e=>u(e)?.slice(0,16);return[{label:"System",value:u(t.system_sid)},{label:t.domain==="BW"?"InfoArea":"Package",value:u(t.package_or_infoarea)},{label:"Changed by",value:u(t.changed_by)},{label:"Changed at",value:r(t.changed_at)},{label:"Extracted",value:r(t.extracted_at)}].filter(e=>!!e.value)}async function yt(t){let r=await t(),e=[...r.edges];for(;r.nextCursor!==null;)r=await t(r.nextCursor),e.push(...r.edges);return e}var ur=(t,r)=>t.name<r.name?-1:t.name>r.name?1:t.what<r.what?-1:t.what>r.what?1:0;function mr(t,r,e){let n=r==="from"?t.fromId:t.toId,s=r==="from"?t.fromTechnicalName:t.toTechnicalName,i=r==="from"?t.fromDisplayName:t.toDisplayName;return{id:s===null?null:n,name:s??n,what:e,title:i&&i!==s?i:void 0}}function xt(t,r){return[...new Map(t.map(n=>[`${r==="from"?n.fromId:n.toId} ${n.kind}`,mr(n,r,Ve(n.kind))])).values()].sort(ur)}function hr(t,r){let e=new Map;for(let n of t){let s=n.depth??1,i=e.get(n.toId);n.toId!==r&&(!i||s<(i.depth??1))&&e.set(n.toId,n)}return[...e.values()].map(n=>({edge:n,depth:n.depth??1})).map(({edge:n,depth:s})=>({depth:s,row:mr(n,"to",`${s} ${s===1?"hop":"hops"}`)})).sort((n,s)=>n.depth-s.depth||ur(n.row,s.row)).map(({row:n})=>n)}var gr=500,fr=3,vr=20,H=class extends b{constructor(){super(...arguments);this.entityId="";this.loaded={};this.failures={};this.expanded=new Set;this.truncated=!1;this.request=0}willUpdate(e){(e.has("entityId")||e.has("transport"))&&this.load()}load(){let e=++this.request;this.loaded={},this.failures={},this.expanded=new Set,this.truncated=!1;let{transport:n,entityId:s}=this;if(!n||!s)return;let i=async(o,d)=>{try{let l=await d();e===this.request&&(this.loaded={...this.loaded,[o]:l})}catch(l){let g=l instanceof Error?l.message:String(l);e===this.request&&(this.failures={...this.failures,[o]:g})}};i("provenance",async()=>pr(await n.callTool("catalog_get",{id:s}))),i("depends-on",async()=>xt(await yt(o=>n.edgesFrom(s,{maxResults:gr,cursor:o})),"to")),i("used-by",async()=>xt(await yt(o=>n.whereUsed(s,{maxResults:gr,cursor:o})),"from")),i("downstream",async()=>{let o=await n.lineage(s,{maxDepth:fr});return e===this.request&&(this.truncated=o.truncated),hr(o.chain,s)}),i("drivers",async()=>(await n.driverTree(s)).filter(o=>o.formula).map(o=>({id:null,name:o.name,what:o.formula,mono:!0})))}renderRow(e){let n=e.id===null?null:{name:"entity",id:e.id},s=n?a`<a class="name mono" href=${D(n)}
          @click=${i=>I(this,i,n)}>${e.name}</a>`:a`<span class="name mono ${e.mono?"":"muted"}">${e.name}</span>`;return a`<li class=${e.mono?"formula":""}>
      <div class="line">${s}<span class="what">${e.what}</span></div>
      ${e.title?a`<div class="meta">${e.title}</div>`:c}
    </li>`}renderList(e,n){if(!n.length)return a`<p class="muted">None</p>`;let s=this.expanded.has(e)||n.length<=vr;return a`<ul>${(s?n:n.slice(0,vr)).map(i=>this.renderRow(i))}</ul>
      ${s?c:a`<button @click=${()=>this.expanded=new Set(this.expanded).add(e)}>
            Show all ${n.length}</button>`}`}renderSection(e,n,s,i){let o=this.failures[e];return a`<section data-section=${e}>
      <erpl-section-label text=${n}></erpl-section-label>
      ${o!==void 0?a`<p class="error" role="alert">Could not load: ${o}</p>`:s===void 0?a`<p class="muted">Loading…</p>`:i(s)}
    </section>`}renderRows(e,n){return this.renderSection(e,n,this.loaded[e],s=>this.renderList(e,s))}render(){if(!this.entityId||!this.transport)return c;let e=this.loaded.drivers?.length||this.failures.drivers!==void 0;return a`${this.renderSection("provenance","Provenance",this.loaded.provenance,n=>a`<erpl-kv-table .entries=${n}></erpl-kv-table>`)}
      ${this.renderRows("depends-on","Depends on")} ${this.renderRows("used-by","Used by")}
      ${this.renderSection("downstream","Downstream",this.loaded.downstream,n=>a`${this.renderList("downstream",n)}
          ${this.truncated?a`<p class="meta">The data flow continues beyond ${fr} hops.</p>`:c}`)}
      ${e?this.renderRows("drivers","Drivers"):c}`}};H.styles=[$,y`
      :host { display: flex; flex-direction: column; gap: var(--space-sm); min-width: 0; }
      section { --kv-key-width: 88px; padding: var(--space-sm); border: 1px solid var(--line);
        border-radius: var(--radius-md); }
      erpl-section-label { margin-bottom: var(--space-xs); }
      ul { margin: 0; padding: 0; list-style: none; }
      li { padding: 3px 0; overflow-wrap: anywhere; }
      li + li { border-top: 1px solid var(--line); }
      .line { display: flex; justify-content: space-between; align-items: baseline; gap: var(--space-xs); }
      .name { min-width: 0; }
      .what { flex: none; font-size: var(--text-meta-size); color: var(--ink-subtle); }
      .formula .line { display: block; }
      .formula .what { display: block; font-family: var(--font-mono); }
      .error { color: var(--danger); overflow-wrap: anywhere; }
      button { margin-top: var(--space-xs); padding: 0; border: 0; background: none; color: var(--primary);
        font: inherit; cursor: pointer; }
      button:hover { text-decoration: underline; }
    `],p([f({attribute:"entity-id"})],H.prototype,"entityId",2),p([R({context:k,subscribe:!0}),f({attribute:!1})],H.prototype,"transport",2),p([v()],H.prototype,"loaded",2),p([v()],H.prototype,"failures",2),p([v()],H.prototype,"expanded",2),p([v()],H.prototype,"truncated",2),H=p([w("erpl-entity-rail")],H);var Tn=100,An=50,Rn=150,E=class extends b{constructor(){super(...arguments);this.selectedId="";this.domain="";this.subtypes=[];this.toggled=new Set;this.listings=new Map;this.text="";this.hits=null;this.error="";this.searches=0}willUpdate(e){e.has("transport")&&(this.types=void 0,this.listings=new Map,this.loadTree()),(e.has("transport")||e.has("domain"))&&this.text&&this.runSearch()}disconnectedCallback(){super.disconnectedCallback(),clearTimeout(this.timer),this.timer=void 0}async attempt(e){this.error="";try{await e()}catch(n){this.error=n instanceof Error?n.message:String(n)}}loadTree(){let e=this.transport;if(e)return this.attempt(async()=>{let[n,s]=await Promise.all([e.objectTypes(),e.objectSubtypes()]);e===this.transport&&(this.types=n,this.subtypes=s)})}loadRows(e,n){let s=this.transport;if(s)return this.attempt(async()=>{let i=this.listings.get(e),o=await s.search("",{...n,maxResults:Tn,cursor:i?.nextCursor??void 0});s!==this.transport||this.listings.get(e)!==i||(this.listings=new Map(this.listings).set(e,{entities:[...i?.entities??[],...o.hits.map(d=>d.entity)],nextCursor:o.hasMore?o.nextCursor:null}))})}async runSearch(e=!1){clearTimeout(this.timer),this.timer=void 0;let n=++this.searches,s=this.transport,i=this.text,o=e?this.hits:null;if(!i||!s){this.hits=null,this.error="";return}await this.attempt(async()=>{let d=await s.search(i,{domain:this.domain||void 0,maxResults:An,cursor:o?.nextCursor??void 0});n===this.searches&&(this.hits={entities:[...o?.entities??[],...d.hits.map(l=>l.entity)],nextCursor:d.hasMore?d.nextCursor:null})})}onInput(){this.text=this.input.value.trim(),clearTimeout(this.timer),this.timer=setTimeout(()=>void this.runSearch(),Rn)}toggle(e,n){let s=new Set(this.toggled);s.delete(e)||s.add(e),this.toggled=s,n&&s.has(e)&&!this.listings.has(e)&&n()}onKeyDown(e){let n=[...this.renderRoot.querySelectorAll("[data-item]")],s=e.composedPath()[0],i=n.indexOf(s),{key:o}=e;if(o==="ArrowDown")n[Math.min(i+1,n.length-1)]?.focus();else if(o==="ArrowUp"&&i>=0)(n[i-1]??this.input).focus();else if(o==="Enter"&&s===this.input)this.timer!==void 0?this.runSearch():this.hits?.entities[0]&&z(this,{name:"entity",id:this.hits.entities[0].id});else if(o==="ArrowRight"&&s.getAttribute("aria-expanded")==="false"||o==="ArrowLeft"&&s.getAttribute("aria-expanded")==="true")s.click();else return;e.preventDefault()}renderRow(e,n){let s={name:"entity",id:e.id},i=e.displayName&&e.displayName!==e.technicalName;return a`<a
      class="item row level-${n}"
      data-item
      href=${D(s)}
      aria-current=${e.id===this.selectedId?"page":c}
      @click=${o=>I(this,o,s)}
    >
      <span class="mono">${e.technicalName}</span>
      ${i?a`<span class="meta" title=${e.displayName}>${e.displayName}</span>`:c}
    </a>`}renderMore(e,n){return a`<button class="item more level-${e}" data-item @click=${n}>Show more</button>`}renderNode(e,n,s,i,o,d){return a`<button
      class="item node level-${i}"
      data-item
      aria-expanded=${String(o)}
      @click=${()=>this.toggle(e,d)}
    >
      <span class="name">${n}</span><span class="meta">${s}</span>
    </button>`}renderListing(e,n,s,i){let o=this.listings.get(e);if(!o)return c;let d=i?o.entities.filter(i):o.entities;return a`${d.map(l=>this.renderRow(l,s))}
    ${o.nextCursor!==null?this.renderMore(s,()=>this.loadRows(e,n)):c}`}renderType({domain:e,objectType:n,count:s}){let i=`${e}/${n}`,o=this.toggled.has(i),d={domain:e,objectType:n},l=this.subtypes.filter(h=>h.domain===e&&h.objectType===n),g=s>l.reduce((h,x)=>h+x.count,0),_=g?()=>this.loadRows(i,d):void 0;return a`${this.renderNode(i,n,s,1,o,_)}
    ${o?a`${l.map(h=>{let x=`${i}/${h.objectSubtype}`,C={...d,objectSubtype:h.objectSubtype},A=this.toggled.has(x);return a`${this.renderNode(x,h.objectSubtype,h.count,2,A,()=>this.loadRows(x,C))}
          ${A?this.renderListing(x,C,3):c}`})}
        ${g?this.renderListing(i,d,2,h=>!h.objectSubtype):c}`:c}`}renderTree(){if(!this.types)return c;let e=this.types.filter(n=>!this.domain||n.domain===this.domain);return e.length?[...new Set(e.map(n=>n.domain))].map(n=>{let s=e.filter(d=>d.domain===n),i=!this.toggled.has(n),o=s.reduce((d,l)=>d+l.count,0);return a`${this.renderNode(n,n,o,0,i)}
      ${i?s.map(d=>this.renderType(d)):c}`}):a`<p class="note">${this.domain?`No ${this.domain} objects`:"The catalog is empty"}</p>`}renderHits(e){return e.entities.length?a`${e.entities.map(n=>this.renderRow(n,0))}
    ${e.nextCursor!==null?this.renderMore(0,()=>this.runSearch(!0)):c}`:a`<p class="note">Nothing matches.</p>`}render(){return a`<div class="top">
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
            <a href=${D({name:"discover"})} @click=${e=>I(this,e,{name:"discover"})}>All domains</a>
          </div>`:c}
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      <nav class="list" aria-label="Catalog" @keydown=${this.onKeyDown}>
        ${this.hits?this.renderHits(this.hits):this.renderTree()}
      </nav>`}};E.styles=[$,y`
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
    `],p([f({attribute:"selected-id"})],E.prototype,"selectedId",2),p([f()],E.prototype,"domain",2),p([R({context:k,subscribe:!0}),f({attribute:!1})],E.prototype,"transport",2),p([v()],E.prototype,"types",2),p([v()],E.prototype,"subtypes",2),p([v()],E.prototype,"toggled",2),p([v()],E.prototype,"listings",2),p([v()],E.prototype,"text",2),p([v()],E.prototype,"hits",2),p([v()],E.prototype,"error",2),p([zt("input")],E.prototype,"input",2),E=p([w("erpl-catalog-explorer")],E);var ie=class extends b{constructor(){super(...arguments);this.selectedId="";this.domain=""}render(){return a`<erpl-catalog-explorer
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
      </div>`}};ie.styles=[$,y`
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
    `],p([f({attribute:"selected-id"})],ie.prototype,"selectedId",2),p([f()],ie.prototype,"domain",2),p([R({context:k,subscribe:!0}),f({attribute:!1})],ie.prototype,"transport",2),ie=p([w("erpl-discover")],ie);var yr=[{key:"json",title:"JSON feed",badge:"full feed",text:"Entities, fields and edges as catalog.feed.v1."},{key:"openmetadata",title:"OpenMetadata",badge:"tables",text:"DDIC and CDS tables for an OpenMetadata ingest."},{key:"mermaid",title:"Mermaid",badge:"diagram",text:"A flowchart of the entities and their edges, for docs."}],We=(t,r)=>t<r?-1:t>r?1:0;function xr(t){let r=new Map;for(let e of t){let n=u(e.package_or_infoarea);if(!n)continue;let s=u(e.domain)??"",i=s==="BW",o=u(e.system_sid)??"",d=`${i?"infoarea":"package"} ${o} ${n}`,l=r.get(d)??{key:d,name:n,infoarea:i,sid:o,domains:[],count:0};l.domains.includes(s)||(l.domains=[...l.domains,s].sort(We)),l.count+=1,r.set(d,l)}return[...r.values()].sort((e,n)=>We(e.domains[0],n.domains[0])||We(e.name,n.name)||We(e.sid,n.sid))}function wr(t){let r=t.next_cursor;return{hits:S(t.hits),next:t.has_more===!0&&typeof r=="number"?r:null}}var br=t=>/^[\w./<>-]+$/.test(t)?t:`'${t.replaceAll("'","'\\''")}'`;function $r(t,r,e){let n=t.infoarea?"--infoarea":"--package";return`erpl-adt catalog build --sid ${br(r||"<SID>")} ${n} ${br(t.name)} --format ${e}`}var Sn=500,U=class extends b{constructor(){super(...arguments);this.error="";this.selected="";this.format="json";this.typedSid="";this.copied="no"}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.scopes=void 0,this.error="",!!e)try{let n=[],s;do{let i=wr(await e.callTool("catalog_search",{query:"",max_results:Sn,cursor:s}));n.push(...i.hits),s=i.next??void 0}while(s!==void 0&&e===this.transport);e===this.transport&&(this.scopes=xr(n))}catch(n){e===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}async copy(e){try{await navigator.clipboard.writeText(e),this.copied="yes"}catch{this.copied="failed"}}renderScopes(e,n){let s=new Set(e.map(i=>i.sid)).size>1;return a`<section>
      <erpl-section-label text="Scope"></erpl-section-label>
      <div class="scopes" role="radiogroup" aria-label="Scope">
        ${e.map(i=>a`<label class="scope">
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
            ${s?a`<span class="meta mono">${i.sid}</span>`:c}
          </label>`)}
      </div>
    </section>`}renderFormats(){return a`<section>
      <erpl-section-label text="Format"></erpl-section-label>
      <div class="tiles" role="radiogroup" aria-label="Format">
        ${yr.map(e=>a`<label class="tile">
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
    </section>`}renderCommand(e){let n=e.sid||this.typedSid,s=$r(e,n,this.format),i=this.format==="openmetadata"&&!e.domains.some(o=>o==="DDIC"||o==="CDS");return a`<section>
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
        <button type="button" ?disabled=${!n} @click=${()=>this.copy(s)}>
          ${this.copied==="yes"?"Copied":"Copy"}
        </button>
      </div>
      ${this.copied==="failed"?a`<p class="note warn" role="alert">Copying is not available here. Select the command and copy it.</p>`:c}
      ${i?a`<p class="note warn">OpenMetadata covers DDIC and CDS only: this scope exports no tables.</p>`:c}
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
    `}};U.styles=[$,Z,y`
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
    `],p([R({context:k,subscribe:!0}),f({attribute:!1})],U.prototype,"transport",2),p([v()],U.prototype,"scopes",2),p([v()],U.prototype,"error",2),p([v()],U.prototype,"selected",2),p([v()],U.prototype,"format",2),p([v()],U.prototype,"typedSid",2),p([v()],U.prototype,"copied",2),U=p([w("erpl-feed-export")],U);var $e=(t,r,e=!1)=>r?a`<span class="muted ${e?"mono":""}" style="font-style:italic">${t}</span>`:a`<span class=${e?"mono":""}>${t}</span>`;function Cr(t,r){return r==="from"?{id:t.fromId,name:t.fromTechnicalName,type:t.fromObjectType,label:t.fromDisplayName}:{id:t.toId,name:t.toTechnicalName,type:t.toObjectType,label:t.toDisplayName}}var _r=(t,r)=>t.resolution!==""&&t.resolution!=="resolved"||Cr(t,r).name===null;function kr(t,r,e,n,s){let i=Cr(t,r);return{id:t.id,cells:[$e(i.name??"Not in the catalog",e,i.name!==null),$e(i.type??"",e),$e(i.label??"",e),$e(n,e)],...i.name===null?{}:{onClick:()=>s(i.id)}}}function wt(t,r,e){return{header:["Name","Type","Description","Relationship"],columns:[3,1,4,2],rows:t.map(n=>{let s=_r(n,r),i=n.resolution!==""&&n.resolution!=="resolved"?` · ${n.resolution}`:"";return kr(n,r,s,`${Ve(n.kind)}${i}`,e)})}}function Tr(t,r){let e=new Map,n=new Set;for(let s of t){let i=e.get(s.toId);(!i||(s.depth??0)<(i.depth??0))&&e.set(s.toId,s),_r(s,"to")||n.add(s.toId)}return{header:["Name","Type","Description","Hops"],columns:[3,1,4,2],rows:[...e.values()].sort((s,i)=>(s.depth??0)-(i.depth??0)).map(s=>({...kr(s,"to",!n.has(s.toId),String(s.depth??""),r),id:s.toId}))}}function Ar(t){return{header:["Field","Formula"],columns:[1,3],rows:t.map(r=>({id:r.name,cells:[$e(r.name,!1,!0),$e(r.formula,!1,!0)]}))}}var $t={"used-by":{label:"Used by",empty:"Nothing uses this entity"},"depends-on":{label:"Depends on",empty:"This entity depends on nothing"},downstream:{label:"Downstream",empty:"Nothing downstream of this entity"},drivers:{label:"Drivers",empty:"No calculated fields"}},Rr=t=>t instanceof Error?t.message:String(t),L=class extends b{constructor(){super(...arguments);this.entityId="";this.lens="used-by";this.failure="";this.moreFailure="";this.loadingMore=!1;this.headerRequest=0;this.request=0}get current(){return te.includes(this.lens)?this.lens:"used-by"}willUpdate(e){let n=e.has("entityId")||e.has("transport");n&&this.loadEntity(),(n||e.has("lens"))&&this.load()}async loadEntity(){let e=++this.headerRequest;if(this.entity=void 0,!(!this.transport||!this.entityId))try{let n=await this.transport.getEntity(this.entityId);e===this.headerRequest&&(this.entity=n)}catch{}}async fetch(e,n){let s=this.entityId;switch(n){case"used-by":case"depends-on":{let i=await this.page(e,n);return{lens:n,edges:i.edges,nextCursor:i.nextCursor}}case"downstream":return{lens:n,lineage:await e.lineage(s)};case"drivers":return{lens:n,fields:await e.driverTree(s)}}}page(e,n,s){let i=s===void 0?{}:{cursor:s};return n==="used-by"?e.whereUsed(this.entityId,i):e.edgesFrom(this.entityId,i)}async load(){let e=++this.request;if(this.data=void 0,this.failure="",this.moreFailure="",this.loadingMore=!1,!(!this.transport||!this.entityId))try{let n=await this.fetch(this.transport,this.current);e===this.request&&(this.data=n)}catch(n){e===this.request&&(this.failure=Rr(n))}}async loadMore(){let e=this.data;if(!this.transport||!e||!("edges"in e)||e.nextCursor===null||this.loadingMore)return;let n=this.request;this.loadingMore=!0,this.moreFailure="";try{let s=await this.page(this.transport,e.lens,e.nextCursor);if(n!==this.request)return;this.data={lens:e.lens,edges:[...e.edges,...s.edges],nextCursor:s.nextCursor}}catch(s){n===this.request&&(this.moreFailure=Rr(s))}n===this.request&&(this.loadingMore=!1)}show(e){this.lens=e,z(this,{name:"relate",id:this.entityId,lens:e})}async onTabKey(e){let n=e.key==="ArrowRight"?1:e.key==="ArrowLeft"?-1:0;if(!n)return;e.preventDefault();let s=te[(te.indexOf(this.current)+n+te.length)%te.length];this.show(s),await this.updateComplete,this.renderRoot.querySelector('[aria-selected="true"]')?.focus()}renderHeader(){let e=this.entity;if(!e)return c;let n={name:"entity",id:e.id};return a`<header>
      <erpl-page-header entity title=${e.displayName||e.technicalName}></erpl-page-header>
      <div class="subtitle mono">${e.domain} · ${e.objectType} ·
        <a href=${D(n)} @click=${s=>I(this,s,n)}>${e.technicalName}</a>
      </div>
    </header>`}table(e){let n=s=>z(this,{name:"entity",id:s});switch(e.lens){case"used-by":return wt(e.edges,"from",n);case"depends-on":return wt(e.edges,"to",n);case"downstream":return Tr(e.lineage.chain,n);case"drivers":return Ar(e.fields)}}renderLens(){if(this.failure)return a`<div class="after" role="alert">
        <span class="error">Could not load this: ${this.failure}</span>
        <button @click=${()=>void this.load()}>Retry</button>
      </div>`;let e=this.data;if(!e)return this.transport?a`<p class="meta">Loading…</p>`:c;let n=this.table(e);return a`
      ${ze(e.lens,a`<erpl-divided-table .header=${n.header} .columns=${n.columns} .rows=${n.rows}
          empty-text=${$t[e.lens].empty}></erpl-divided-table>`)}
      ${e.lens==="downstream"&&e.lineage.truncated?a`<p class="after meta">The flow goes on beyond what is shown.</p>`:c}
      ${"edges"in e&&e.nextCursor!==null?a`<div class="after">
            <button ?disabled=${this.loadingMore} @click=${()=>void this.loadMore()}>Load more</button>
            ${this.moreFailure?a`<span class="error" role="alert">Could not load more: ${this.moreFailure}</span>`:c}
          </div>`:c}
    `}render(){if(!this.entityId)return a`<p class="note">Select an entity</p>`;if(this.entity===null)return a`<p class="note">This entity is not in the catalog.</p>`;let e=this.current;return a`
      ${this.renderHeader()}
      <div class="toolbar" role="tablist" aria-label="Relationships" @keydown=${this.onTabKey}>
        ${te.map(n=>a`<button role="tab" aria-selected=${String(n===e)}
            tabindex=${n===e?"0":"-1"} @click=${()=>this.show(n)}>${$t[n].label}</button>`)}
      </div>
      <div role="tabpanel" aria-label=${$t[e].label}>${this.renderLens()}</div>
    `}};L.styles=[$,y`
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
    `],p([f({attribute:"entity-id"})],L.prototype,"entityId",2),p([f()],L.prototype,"lens",2),p([R({context:k,subscribe:!0}),f({attribute:!1})],L.prototype,"transport",2),p([v()],L.prototype,"entity",2),p([v()],L.prototype,"data",2),p([v()],L.prototype,"failure",2),p([v()],L.prototype,"moreFailure",2),p([v()],L.prototype,"loadingMore",2),L=p([w("erpl-relationships")],L);var Er=t=>t.slice(0,16);function On(t){let[r,e,n]=t.slice(0,10).split("-").map(Number);return!r||!e||!n?Er(t):`${Ke(new Date(r,e-1,n),new Date)} ${t.slice(11,16)}`}function Sr(t,r){if(t==="ok"||t==="")return c;let e=t.charAt(0).toUpperCase()+t.slice(1);return a`<erpl-pill slot=${r??c} kind="warning">${e}</erpl-pill>`}var Or=t=>t.finishedAt||t.startedAt,oe=class extends b{constructor(){super(...arguments);this.error=""}willUpdate(e){e.has("transport")&&this.load()}async load(){let e=this.transport;if(this.data=void 0,this.error="",!!e)try{let[n,s]=await Promise.all([e.stats(),e.syncStatus()]);e===this.transport&&(this.data={stats:n,runs:s})}catch(n){e===this.transport&&(this.error=n instanceof Error?n.message:String(n))}}renderStrip(e){let n=[["Entities",e.entityCount],["Fields",e.fieldCount],["Edges",e.edgeCount],["Unresolved",e.unresolvedEdgeCount,e.unresolvedEdgeCount>0],["Curated",e.curatedEntityCount]];return a`<div class="strip">
      ${n.map(([s,i,o])=>a`<div class="stat">
          <div class="caps">${s.toUpperCase()}</div>
          <div class="value ${o?"warn":""}">${i}</div>
        </div>`)}
    </div>`}renderRuns(e){let n=e.map(s=>({id:s.id,cells:[a`<span class="mono">${Er(Or(s))}</span>`,s.scope,a`<span class="muted">${s.mode}</span>`,a`<div style="display:flex;flex-wrap:wrap;align-items:center;gap:var(--space-xs)">
          <span>${rr(s)}</span>${Sr(s.status)}
        </div>`]}));return a`<erpl-section-label text="Runs"></erpl-section-label>
      <erpl-divided-table
        .header=${["Finished","Scope","Mode","Result"]}
        .columns=${[2,3,2,4]}
        .rows=${n}
        empty-text="No sync runs yet"
      ></erpl-divided-table>`}render(){let e=this.data?.runs[0];return a`
      <erpl-page-header title="Sync status" subtitle=${e?`Last run ${On(Or(e))} · ${e.scope}`:""}>
        ${e?Sr(e.status,"pill"):c}
      </erpl-page-header>
      ${this.error?a`<p class="error" role="alert">${this.error}</p>`:c}
      ${this.data?[this.renderStrip(this.data.stats),this.renderRuns(this.data.runs)]:c}
      ${this.transport&&!this.data&&!this.error?a`<p class="meta">Loading…</p>`:c}
    `}};oe.styles=[$,Z,y`
      :host { padding: var(--space-lg) var(--space-xl); }
      .strip { display: flex; flex-wrap: wrap; margin: var(--space-lg) 0; border-block: 1px solid var(--line); }
      .stat { flex: 1 1 100px; padding: var(--space-sm) var(--space-md); }
      .stat + .stat { border-left: 1px solid var(--line); }
      .stat:first-child { padding-left: 0; }
      .value { font-size: var(--text-entity-title-size); font-weight: var(--text-entity-title-weight); }
      .warn { color: var(--warning-ink); }
      .error { margin-top: var(--space-md); color: var(--danger); }
    `],p([R({context:k,subscribe:!0}),f({attribute:!1})],oe.prototype,"transport",2),p([v()],oe.prototype,"data",2),p([v()],oe.prototype,"error",2),oe=p([w("erpl-sync-status")],oe);var X=class extends b{constructor(){super();this.route={name:"discover"};this.addEventListener(ut,e=>{e.stopPropagation(),this.router?.navigate(e.detail.route)})}connectedCallback(){super.connectedCallback(),this.router=new qe,this.route=this.router.route,this.router.subscribe(e=>this.route=e)}disconnectedCallback(){this.router?.dispose(),super.disconnectedCallback()}render(){let e=this.route.name==="discover"||this.route.name==="entity";return a`<erpl-sidebar .route=${this.route}></erpl-sidebar>
      <main class=${e?"flush":""}>${this.view(this.route)}</main>`}view(e){switch(e.name){case"discover":case"entity":return a`<erpl-discover
          selected-id=${e.name==="entity"?e.id:""}
          domain=${e.name==="discover"&&e.domain||c}
        ></erpl-discover>`;case"relate":return a`<erpl-relationships entity-id=${e.id} lens=${e.lens??"used-by"}></erpl-relationships>`;case"curate":return a`<erpl-curate entity-id=${e.id}></erpl-curate>`;case"sync":return a`<erpl-sync-status></erpl-sync-status>`;case"feed":return a`<erpl-feed-export></erpl-feed-export>`}}};X.styles=[$,y`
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
    `],p([dt({context:k}),f({attribute:!1})],X.prototype,"transport",2),p([v()],X.prototype,"route",2),X=p([w("erpl-app-shell")],X);function En(t){return{periods:T(t.periods),calculationType:m(t.calculation_type),stockKeyfigure:m(t.stock_keyfigure),demandKeyfigure:m(t.demand_keyfigure),timeGranularity:m(t.time_granularity)}}function Pn(t){let r=M(t.infoobject);if(!r)return null;let e=M(r.stock_coverage),n=m(r.iobj_type),s=m(r.inventory_type);return{iobjType:n,aggregation:m(r.aggregation),exceptionAggregation:m(r.exception_aggregation),exceptionRefIobj:m(r.exception_ref_iobj),unitIobj:m(r.unit_iobj),fixedUnit:m(r.fixed_unit),fixedCurrency:m(r.fixed_currency),decimals:T(r.decimals),inventoryType:s,inflowIobj:m(r.inflow_iobj),outflowIobj:m(r.outflow_iobj),valueChangeIobj:m(r.value_change_iobj),stockCoverage:e&&En(e),hasMasterData:O(r.has_master_data),hasTexts:O(r.has_texts),textsLanguageDependent:O(r.texts_language_dependent),textsTimeDependent:O(r.texts_time_dependent),hasHierarchies:O(r.has_hierarchies),hierarchyTimeDependency:m(M(r.hierarchy_props)?.time_dependency),compounding:Q(S(t.iobj_compounding).map(i=>i.compound_iobj)),attributes:S(t.iobj_attributes).map(i=>({name:m(i.attribute_iobj)??"",type:m(i.attr_type),timeDependent:O(i.time_dependent),navName:m(i.nav_name)})),isKeyFigure:n==="KYF",isNonCumulative:s==="1"||s==="2"}}var Pr={activate_data:["Activate data","activateData"],write_changelog:["Write change log","writeChangelog"],unique_records:["Unique data records","uniqueDataRecords"],direct_update:["Direct update","directUpdate"],planning_mode:["Planning mode","planningMode"],is_ncum:["Non-cumulative key figures","isNcum"],snapshot:["Snapshot scenario","snapShotScenario"],cube_delta_only:["Cube delta only","cubeDeltaOnly"]};function Nn(t){let r=M(t.adso_settings);if(!r)return null;let e=new Set(["ncumtim",...Object.values(Pr).map(([,i])=>i)]),n=[];for(let[i,[o]]of Object.entries(Pr)){let d=O(r[i]);d!==null&&n.push({label:o,value:d?"Yes":"No"})}let s=m(r.ncum_time);s!==null&&n.push({label:"Non-cumulative time characteristic",value:s});for(let[i,o]of Object.entries(M(r.settings)??{})){let d=m(o);!e.has(i)&&d!==null&&n.push({label:i,value:d})}return{modelType:m(r.model_type),rows:n}}function jn(t){let r={};for(let[e,n]of Object.entries(t)){let s=m(n);s!==null&&(r[e]=s)}return{leftFields:Q(t.left_fields),rightFields:Q(t.right_fields),properties:r}}function Dn(t){return["hcpr_settings","hcpr_nodes","hcpr_inputs","hcpr_mappings"].some(e=>e in t)?{nodes:S(t.hcpr_nodes).map(e=>({name:m(e.node)??"",type:m(e.node_type),isDefault:O(e.is_default)??!1,joins:S(e.joins).map(jn)})),inputs:S(t.hcpr_inputs).map(e=>({node:m(e.node)??"",input:m(e.input)??"",alias:m(e.alias),provider:m(e.provider),providerType:m(e.provider_type)})),mappings:S(t.hcpr_mappings).map(e=>({node:m(e.node)??"",input:m(e.input)??"",target:m(e.target_field)??"",source:m(e.source_field),constant:typeof e.constant=="string"?e.constant:null,isNull:O(e.is_null)??!1}))}:null}function In(t){if(!["trfn_settings","trfn_rules","trfn_routines"].some(n=>n in t))return null;let e=M(t.trfn_settings);return{sourceName:m(e?.source_name),sourceType:m(e?.source_type),targetName:m(e?.target_name),targetType:m(e?.target_type),rules:S(t.trfn_rules).map(n=>({ruleId:m(n.rule_id),groupId:m(n.group_id),ruleType:m(n.rule_type),kind:m(n.kind),sourceFields:Q(n.source_fields),targetFields:Q(n.target_fields),formula:m(n.formula),constant:m(n.constant),lookupObject:m(n.lookup_object),lookupType:m(n.lookup_type),routineClass:m(n.routine_class),routineMethod:m(n.routine_method)})),routines:S(t.trfn_routines).map(n=>({kind:m(n.kind),className:m(n.class_name),method:m(n.method),field:m(n.field),source:m(n.abap_source)}))}}function Nr(t){if(!P(t))return null;let r=Q(t.unknown_parts);return{raw:t,infoObject:Pn(t),adso:Nn(t),hcpr:Dn(t),trfn:In(t),schemaComplete:O(t.schema_complete)??!0,unknownParts:r,unknownPartsTotal:T(t.unknown_parts_total)??r.length}}function Mn(t){let r=M(t?.exception_aggregation),e=m(r?.type);if(!r||e===null)return null;let n=Q(r.ref_characteristics),s=n.length?n.join(", "):m(r.ref_characteristic);return s===null?e:`${e} by ${s}`}function Ln(t){let r=M(t.annotations);return{name:u(t.name)??"",dataType:u(t.data_type),role:u(t.role),description:u(t.description),length:T(t.length),decimals:T(t.decimals),aggregation:u(t.aggregation),unit:u(t.unit),formula:u(t.formula),isKey:O(t.is_key)??!1,checkTable:u(t.check_table),fixedValues:Array.isArray(t.fixed_values)?t.fixed_values:null,sourceExpression:u(t.source_expression),annotations:Array.isArray(t.annotations)?t.annotations:null,notes:r,exceptionAggregation:Mn(r),nonCumulative:r?.non_cumulative===!0}}function Ge(t){let r=u(t.biz_curated_by),e=u(t.biz_curated_at);return{id:u(t.id)??"",domain:u(t.domain)??"",objectType:u(t.object_type)??"",objectSubtype:u(t.object_subtype),technicalName:u(t.technical_name)??"",displayName:u(t.display_name)??"",packageOrInfoarea:u(t.package_or_infoarea),bizDefinition:u(t.biz_definition),bizOwner:u(t.biz_owner),bizLob:u(t.biz_lob),bizConfidentiality:u(t.biz_confidentiality),bizCuratedBy:r,bizCuratedAt:e,extractedAt:u(t.extracted_at),changedAt:u(t.changed_at),sourceTable:u(t.source_table),fields:S(t.fields).map(Ln),bw:Nr(t.bw),isCurated:r!==null||e!==null}}function jr(t){return{hits:S(t.hits).map(r=>({entity:Ge(r),score:typeof r.score=="number"?r.score:0})),hasMore:O(t.has_more)??!1,nextCursor:T(t.next_cursor)}}function Dr(t){return{id:u(t.id)??"",fromId:u(t.from_id)??"",toId:u(t.to_id)??"",kind:u(t.kind)??"",resolution:u(t.resolution)??"",detail:M(t.detail),depth:T(t.depth),fromTechnicalName:u(t.from_technical_name),fromObjectType:u(t.from_object_type),fromDisplayName:u(t.from_display_name),toTechnicalName:u(t.to_technical_name),toObjectType:u(t.to_object_type),toDisplayName:u(t.to_display_name)}}function Ct(t){return{edges:S(t.edges).map(Dr),hasMore:O(t.has_more)??!1,nextCursor:T(t.next_cursor)}}function Ir(t){return{chain:S(t.chain).map(Dr),truncated:O(t.truncated)??!1,truncatedBy:u(t.truncated_by)}}function Mr(t){return S(t.fields).map(r=>({name:u(r.name)??"",formula:u(r.formula)??""}))}function Bn(t){return{id:u(t.id)??"",startedAt:u(t.started_at)??"",finishedAt:u(t.finished_at)??"",mode:u(t.mode)??"",scope:u(t.scope)??"",added:T(t.added)??0,changed:T(t.changed)??0,removed:T(t.removed)??0,unchanged:T(t.unchanged)??0,status:u(t.status)??""}}function Lr(t){return S(t.runs).map(Bn)}function Br(t){let r=M(t.cache_last_run);return{entityCount:T(t.entity_count)??0,fieldCount:T(t.field_count)??0,edgeCount:T(t.edge_count)??0,unresolvedEdgeCount:T(t.unresolved_edge_count)??0,curatedEntityCount:T(t.curated_entity_count)??0,schemaVersion:T(t.schema_version)??0,cacheSyncedAt:u(t.cache_synced_at),cacheLastRun:r&&{finishedAt:u(r.finished_at)??"",scope:u(r.scope)??"",status:u(r.status)??""}}}function Ur(t){return{domain:u(t.domain)??"",objectType:u(t.object_type)??"",count:T(t.count)??0}}function qr(t){return S(t.types).map(Ur)}function Hr(t){return S(t.subtypes).map(r=>({...Ur(r),objectSubtype:u(r.object_subtype)??""}))}var N=class extends Error{constructor(e,n,s){super(n);this.kind=e;this.name="CatalogError";this.code=s}};function zr(t){let{code:r,message:e}=t??{};return new N("rpc",typeof e=="string"?e:"Unknown MCP error",typeof r=="number"?r:void 0)}function Fr(t){if(t instanceof N)return t;let r=t instanceof Error?t.message:String(t);return new N("transport",r)}var Un=t=>Object.fromEntries(Object.entries(t).filter(([,r])=>r!==void 0));function qn(t){let r=Array.isArray(t.content)?t.content[0]:void 0,e=P(r)&&typeof r.text=="string"?r.text:"The tool failed";try{let n=JSON.parse(e),s=P(n)&&P(n.error)?n.error:n;if(P(s)&&typeof s.message=="string")return new N("tool",s.message)}catch{}return new N("tool",e)}function Hn(t){if(!P(t))throw new N("protocol","Empty response from the MCP server");if(t.isError===!0)throw qn(t);if(P(t.structuredContent))return t.structuredContent;let r=Array.isArray(t.content)?t.content[0]:void 0;if(P(r)&&typeof r.text=="string"){try{let e=JSON.parse(r.text);if(P(e))return e}catch{}throw new N("protocol","The tool returned no JSON object")}throw new N("protocol","The tool returned no content")}var Ye=class{async callTool(r,e={}){return Hn(await this.toolsCall(r,Un(e)))}async search(r,e={}){return jr(await this.callTool("catalog_search",{query:r,mode:e.mode,max_results:e.maxResults,cursor:e.cursor,domain:e.domain,object_type:e.objectType,subtype:e.objectSubtype,curated_only:e.curatedOnly}))}async getEntity(r){try{return Ge(await this.callTool("catalog_get",{id:r}))}catch(e){if(e instanceof N&&e.message.startsWith("No entity with id"))return null;throw e}}async whereUsed(r,e={}){let n={id:r,max_results:e.maxResults,cursor:e.cursor};return Ct(await this.callTool("catalog_where_used",n))}async edgesFrom(r,e={}){return Ct(await this.callTool("catalog_edges",{id:r,kinds:e.kinds?.length?e.kinds:void 0,max_results:e.maxResults,cursor:e.cursor}))}async lineage(r,e={}){let n={id:r,max_depth:e.maxDepth};return Ir(await this.callTool("catalog_lineage",n))}async driverTree(r){return Mr(await this.callTool("catalog_driver_tree",{id:r}))}async syncStatus(r={}){let e={max_results:r.maxResults};return Lr(await this.callTool("catalog_sync_status",e))}async stats(){return Br(await this.callTool("catalog_stats"))}async objectTypes(r){let e={query:r||void 0};return qr(await this.callTool("catalog_object_types",e))}async objectSubtypes(r){let e={query:r||void 0};return Hr(await this.callTool("catalog_object_subtypes",e))}async annotate(r,e){let{definition:n,owner:s,lob:i,confidentiality:o}=e;await this.callTool("catalog_annotate",{id:r,definition:n,owner:s,lob:i,confidentiality:o})}};var Qe=class extends Ye{constructor(e={}){super();this.nextId=1;this.url=`${(e.baseUrl??"").replace(/\/+$/,"")}/mcp`,this.fetch=e.fetch??((n,s)=>fetch(n,s)),this.timeoutMs=e.timeoutMs??3e4}async toolsCall(e,n){let s,i;try{s=await this.fetch(this.url,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify({jsonrpc:"2.0",id:this.nextId++,method:"tools/call",params:{name:e,arguments:n}}),signal:AbortSignal.timeout(this.timeoutMs)}),i=await s.text()}catch(d){throw Fr(d)}let o;try{o=JSON.parse(i)}catch{}if(o?.error)throw zr(o.error);if(!s.ok)throw new N("transport",`The catalog server answered HTTP ${s.status}`);if(!o)throw new N("protocol","The catalog server did not answer with JSON");return o.result}};var Jr=document.querySelector("erpl-app-shell");Jr instanceof X&&(Jr.transport=new Qe);
