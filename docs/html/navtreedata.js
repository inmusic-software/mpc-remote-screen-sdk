/*
 @licstart  The following is the entire license notice for the JavaScript code in this file.

 The MIT License (MIT)

 Copyright (C) 1997-2020 by Dimitri van Heesch

 Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 and associated documentation files (the "Software"), to deal in the Software without restriction,
 including without limitation the rights to use, copy, modify, merge, publish, distribute,
 sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all copies or
 substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
 BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

 @licend  The above is the entire license notice for the JavaScript code in this file
*/
var NAVTREE =
[
  [ "inMusic Remote Screen SDK", "index.html", [
    [ "What is in the SDK", "index.html#sdk_layers", null ],
    [ "Programming model", "index.html#sdk_model", null ],
    [ "MIDI and audio", "index.html#sdk_ports", null ],
    [ "Thread safety", "index.html#sdk_threads", null ],
    [ "Versioning", "index.html#sdk_versions", null ],
    [ "inMusic Remote Screen Protocol", "md_docs_2protocol_2protocol.html", [
      [ "Contents", "md_docs_2protocol_2protocol.html#contents", null ],
      [ "1. Introduction", "md_docs_2protocol_2protocol.html#autotoc_md1-introduction", null ],
      [ "2. Conformance language", "md_docs_2protocol_2protocol.html#autotoc_md2-conformance-language", null ],
      [ "3. Overview and layering", "md_docs_2protocol_2protocol.html#autotoc_md3-overview-and-layering", null ],
      [ "4. Data types and endianness", "md_docs_2protocol_2protocol.html#autotoc_md4-data-types-and-endianness", null ],
      [ "5. USB transport", "md_docs_2protocol_2protocol.html#autotoc_md5-usb-transport", [
        [ "5.1 When the interface is present", "md_docs_2protocol_2protocol.html#autotoc_md51-when-the-interface-is-present", null ],
        [ "5.2 Device descriptor", "md_docs_2protocol_2protocol.html#autotoc_md52-device-descriptor", null ],
        [ "5.3 Remote screen interface", "md_docs_2protocol_2protocol.html#autotoc_md53-remote-screen-interface", null ],
        [ "5.4 Which endpoint carries what", "md_docs_2protocol_2protocol.html#autotoc_md54-which-endpoint-carries-what", null ],
        [ "5.5 Windows driver binding", "md_docs_2protocol_2protocol.html#autotoc_md55-windows-driver-binding", null ],
        [ "5.6 Opening the device", "md_docs_2protocol_2protocol.html#autotoc_md56-opening-the-device", null ]
      ] ],
      [ "6. Reserved", "md_docs_2protocol_2protocol.html#autotoc_md6-reserved", null ],
      [ "7. Message framing", "md_docs_2protocol_2protocol.html#autotoc_md7-message-framing", [
        [ "7.1 Message layout", "md_docs_2protocol_2protocol.html#autotoc_md71-message-layout", null ],
        [ "7.2 Size limits", "md_docs_2protocol_2protocol.html#autotoc_md72-size-limits", null ],
        [ "7.3 Reassembly", "md_docs_2protocol_2protocol.html#autotoc_md73-reassembly", null ]
      ] ],
      [ "8. Service multiplexing", "md_docs_2protocol_2protocol.html#autotoc_md8-service-multiplexing", null ],
      [ "9. Session lifecycle", "md_docs_2protocol_2protocol.html#autotoc_md9-session-lifecycle", [
        [ "9.1 Sequence", "md_docs_2protocol_2protocol.html#autotoc_md91-sequence", null ],
        [ "9.2 Discovery and open", "md_docs_2protocol_2protocol.html#autotoc_md92-discovery-and-open", null ],
        [ "9.3 Service enablement", "md_docs_2protocol_2protocol.html#autotoc_md93-service-enablement", null ],
        [ "9.4 Keepalive", "md_docs_2protocol_2protocol.html#autotoc_md94-keepalive", null ],
        [ "9.5 Disconnect", "md_docs_2protocol_2protocol.html#autotoc_md95-disconnect", null ],
        [ "9.6 Reconnect", "md_docs_2protocol_2protocol.html#autotoc_md96-reconnect", null ]
      ] ],
      [ "10. Ping-pong service (keepalive)", "md_docs_2protocol_2protocol.html#autotoc_md10-ping-pong-service-keepalive", [
        [ "10.1 Message layout", "md_docs_2protocol_2protocol.html#autotoc_md101-message-layout", null ],
        [ "10.2 Timing constants", "md_docs_2protocol_2protocol.html#autotoc_md102-timing-constants", null ],
        [ "10.3 Device behaviour", "md_docs_2protocol_2protocol.html#autotoc_md103-device-behaviour", null ],
        [ "10.4 Host behaviour", "md_docs_2protocol_2protocol.html#autotoc_md104-host-behaviour", null ]
      ] ],
      [ "11. Control service", "md_docs_2protocol_2protocol.html#autotoc_md11-control-service", [
        [ "11.1 Message layout", "md_docs_2protocol_2protocol.html#autotoc_md111-message-layout", null ],
        [ "11.2 Semantics", "md_docs_2protocol_2protocol.html#autotoc_md112-semantics", null ],
        [ "11.3 Handshake", "md_docs_2protocol_2protocol.html#autotoc_md113-handshake", null ],
        [ "11.4 Message catalogue", "md_docs_2protocol_2protocol.html#autotoc_md114-message-catalogue", null ]
      ] ],
      [ "12. Remote screen service (image stream)", "md_docs_2protocol_2protocol.html#autotoc_md12-remote-screen-service-image-stream", [
        [ "12.1 Model", "md_docs_2protocol_2protocol.html#autotoc_md121-model", null ],
        [ "12.2 Message layout", "md_docs_2protocol_2protocol.html#autotoc_md122-message-layout", null ],
        [ "12.3 Pixel data", "md_docs_2protocol_2protocol.html#autotoc_md123-pixel-data", null ],
        [ "12.4 Device decoding rules", "md_docs_2protocol_2protocol.html#autotoc_md124-device-decoding-rules", null ],
        [ "12.5 Compression", "md_docs_2protocol_2protocol.html#autotoc_md125-compression", null ],
        [ "12.6 Rate and flow control", "md_docs_2protocol_2protocol.html#autotoc_md126-rate-and-flow-control", null ]
      ] ],
      [ "13. Touch input service", "md_docs_2protocol_2protocol.html#autotoc_md13-touch-input-service", [
        [ "13.1 Message layout", "md_docs_2protocol_2protocol.html#autotoc_md131-message-layout", null ],
        [ "13.2 Fields", "md_docs_2protocol_2protocol.html#autotoc_md132-fields", null ],
        [ "13.3 Event kinds", "md_docs_2protocol_2protocol.html#autotoc_md133-event-kinds", null ]
      ] ],
      [ "14. Message block service (reserved)", "md_docs_2protocol_2protocol.html#autotoc_md14-message-block-service-reserved", null ],
      [ "15. Versioning and compatibility", "md_docs_2protocol_2protocol.html#autotoc_md15-versioning-and-compatibility", [
        [ "15.1 Version indicators", "md_docs_2protocol_2protocol.html#autotoc_md151-version-indicators", null ],
        [ "15.2 Control protocol versions", "md_docs_2protocol_2protocol.html#autotoc_md152-control-protocol-versions", null ],
        [ "15.3 Compatibility rules", "md_docs_2protocol_2protocol.html#autotoc_md153-compatibility-rules", null ]
      ] ],
      [ "16. Error handling", "md_docs_2protocol_2protocol.html#autotoc_md16-error-handling", null ],
      [ "17. Device table", "md_docs_2protocol_2protocol.html#autotoc_md17-device-table", [
        [ "17.1 Akai Professional (VID <span class=\"tt\">0x09E8</span>)", "md_docs_2protocol_2protocol.html#autotoc_md171-akai-professional-vid-0x09e8", null ],
        [ "17.2 Products that share a PID", "md_docs_2protocol_2protocol.html#autotoc_md172-products-that-share-a-pid", null ]
      ] ],
      [ "18. Known limitations", "md_docs_2protocol_2protocol.html#autotoc_md18-known-limitations", null ],
      [ "Appendix A: Worked byte examples", "md_docs_2protocol_2protocol.html#appendix-a-worked-byte-examples", [
        [ "A.1 Ping-pong", "md_docs_2protocol_2protocol.html#a1-ping-pong", null ],
        [ "A.2 Control message", "md_docs_2protocol_2protocol.html#a2-control-message", null ],
        [ "A.3 Image update", "md_docs_2protocol_2protocol.html#a3-image-update", null ],
        [ "A.4 Touch event", "md_docs_2protocol_2protocol.html#a4-touch-event", null ]
      ] ]
    ] ],
    [ "Topics", "topics.html", "topics" ],
    [ "Data Structures", "annotated.html", [
      [ "Data Structures", "annotated.html", "annotated_dup" ],
      [ "Data Structure Index", "classes.html", null ],
      [ "Class Hierarchy", "hierarchy.html", "hierarchy" ],
      [ "Data Fields", "functions.html", [
        [ "All", "functions.html", null ],
        [ "Functions", "functions_func.html", null ],
        [ "Variables", "functions_vars.html", null ]
      ] ]
    ] ],
    [ "Files", "files.html", [
      [ "File List", "files.html", "files_dup" ],
      [ "Globals", "globals.html", [
        [ "All", "globals.html", null ],
        [ "Functions", "globals_func.html", null ],
        [ "Typedefs", "globals_type.html", null ],
        [ "Enumerations", "globals_enum.html", null ],
        [ "Enumerator", "globals_eval.html", null ],
        [ "Macros", "globals_defs.html", null ]
      ] ]
    ] ]
  ] ]
];

var NAVTREEINDEX =
[
"annotated.html",
"structirs__device__stats.html"
];

const SYNCONMSG = 'click to disable panel synchronization';
const SYNCOFFMSG = 'click to enable panel synchronization';
const LISTOFALLMEMBERS = 'List of all members';