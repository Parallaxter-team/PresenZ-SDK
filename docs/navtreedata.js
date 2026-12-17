/*
@ @licstart  The following is the entire license notice for the
JavaScript code in this file.

Copyright (C) 1997-2017 by Dimitri van Heesch

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

@licend  The above is the entire license notice
for the JavaScript code in this file
*/
var NAVTREE =
[
  [ "PresenZ SDK", "index.html", [
    [ "PresenZ plugin SDK - Programmer Manual", "index.html#autotoc_md93", [
      [ "Table of Contents", "index.html#autotoc_md94", null ]
    ] ],
    [ "General flow", "flow.html", [
      [ "1.1 Detection Phase", "flow.html#autotoc_md0", null ],
      [ "1.2 Render Phase", "flow.html#autotoc_md1", null ],
      [ "1.3 PresenZ Maker", "flow.html#autotoc_md2", null ]
    ] ],
    [ "Renderer requirements & recommendations", "requirements.html", [
      [ "2.1 Requirements", "requirements.html#autotoc_md3", [
        [ "2.1.1 Control the sub-sampling mechanism", "requirements.html#autotoc_md4", null ],
        [ "2.1.2 Ability to start a few renders in a row", "requirements.html#autotoc_md5", null ],
        [ "2.1.3 Ability to check if there’s a line of sight from point A to point B", "requirements.html#autotoc_md6", null ],
        [ "2.1.4 Ability to redefine ray origin/direction (and optionally derivatives)", "requirements.html#autotoc_md7", null ],
        [ "2.1.5 Extract hit location and normal for each sample hit", "requirements.html#autotoc_md8", null ],
        [ "2.1.6 Shade a target viewed location from a custom viewpoint", "requirements.html#autotoc_md9", null ]
      ] ],
      [ "2.2 Recommandations", "requirements.html#autotoc_md10", [
        [ "2.2.1 Ability to extract user properties from geometries", "requirements.html#autotoc_md11", null ],
        [ "2.2.2 Ability to shade twice in a row from different viewpoint", "requirements.html#autotoc_md12", null ],
        [ "2.2.3 Ability to extract velocity at specific location", "requirements.html#autotoc_md13", null ]
      ] ]
    ] ],
    [ "Initialization/Termination", "init_termination.html", [
      [ "3.1 Setting up PresenZ error reporting system", "init_termination.html#autotoc_md14", null ],
      [ "3.2 Phase initialization", "init_termination.html#autotoc_md15", null ],
      [ "3.3 Phase set up", "init_termination.html#autotoc_md16", [
        [ "3.3.1 Setting up AOVs", "init_termination.html#autotoc_md17", null ],
        [ "3.3.2 Setting up Rendering Resolution", "init_termination.html#autotoc_md18", [
          [ "3.3.2.1 First phase", "init_termination.html#autotoc_md19", null ],
          [ "3.3.2.2 Second phase", "init_termination.html#autotoc_md20", null ]
        ] ]
      ] ],
      [ "3.4 Phase Begin and Termination", "init_termination.html#autotoc_md21", null ]
    ] ],
    [ "Detection phase and render phase", "phases.html", [
      [ "4.1 Detection phase", "phases.html#autotoc_md22", [
        [ "4.1.1 Requirements", "phases.html#autotoc_md23", null ],
        [ "4.1.2 Casting Detection Rays", "phases.html#autotoc_md24", null ],
        [ "4.1.3 Creating a hit test callback function", "phases.html#autotoc_md25", [
          [ "4.1.3 Passing the hit test callback function to PresenZ", "phases.html#autotoc_md26", null ]
        ] ]
      ] ],
      [ "4.2 Render phase", "phases.html#autotoc_md27", [
        [ "4.2.1 Requirements", "phases.html#autotoc_md28", null ],
        [ "4.2.2 Casting Render Rays", "phases.html#autotoc_md29", null ],
        [ "4.2.3 Shading the Render Rays", "phases.html#autotoc_md30", null ],
        [ "4.2.4 Forwarding the shaded pixels to PresenZ", "phases.html#autotoc_md31", [
          [ "Bucket Mode ON", "phases.html#autotoc_md32", null ],
          [ "Bucket Mode OFF", "phases.html#autotoc_md33", null ]
        ] ],
        [ "4.2.5 Forwarding AOVs to PresenZ", "phases.html#autotoc_md34", null ]
      ] ]
    ] ],
    [ "Threading and data management", "threading.html", [
      [ "5.1 Internal Bucket system", "threading.html#autotoc_md35", [
        [ "5.1.2 Bucket initialization/termination", "threading.html#autotoc_md36", [
          [ "Initialization", "threading.html#autotoc_md37", null ],
          [ "Termination", "threading.html#autotoc_md38", null ]
        ] ],
        [ "5.1.3 Sending data to a bucket", "threading.html#autotoc_md39", [
          [ "Detection Phase", "threading.html#autotoc_md40", null ],
          [ "Render Phase", "threading.html#autotoc_md41", null ]
        ] ],
        [ "5.1.4 Serializing buckets for distributed rendering", "threading.html#autotoc_md42", null ]
      ] ],
      [ "5.2 Data Flow mode", "threading.html#autotoc_md43", [
        [ "5.2.1 System Initialization", "threading.html#autotoc_md44", null ],
        [ "5.2.2 Detection Phase", "threading.html#autotoc_md45", null ],
        [ "5.2.3 Render Phase", "threading.html#autotoc_md46", null ]
      ] ]
    ] ],
    [ "Transparency", "transparencies.html", [
      [ "6.1 Initialization", "transparencies.html#autotoc_md47", null ],
      [ "6.2 Easy detection of transparent geometry with tags", "transparencies.html#autotoc_md48", null ],
      [ "6.3 Referencing transparent geometry", "transparencies.html#autotoc_md49", null ]
    ] ],
    [ "Stereoscopic images", "stereo.html", [
      [ "7.1 if you can’t change the ray properties during shading", "stereo.html#autotoc_md50", null ]
    ] ],
    [ "Misc.: Hair and Animation", "hair.html", [
      [ "8.1 Hair", "hair.html#autotoc_md51", null ],
      [ "8.2 Animations", "hair.html#autotoc_md52", [
        [ "8.2.1 Frame numbering", "hair.html#autotoc_md53", null ],
        [ "8.2.2 Movement interpolation", "hair.html#autotoc_md54", null ]
      ] ]
    ] ],
    [ "Render Samples", "samples.html", null ],
    [ "Cryptomatte Support", "cryptomatte.html", null ],
    [ "Implementation in Arnold", "arnold.html", [
      [ "11.1 Camera", "arnold.html#autotoc_md71", null ],
      [ "11.2 AOV shader", "arnold.html#autotoc_md72", null ],
      [ "11.3 Intersection shader", "arnold.html#autotoc_md73", null ],
      [ "11.4 Volume shader", "arnold.html#autotoc_md74", null ],
      [ "11.5 Filter", "arnold.html#autotoc_md75", null ],
      [ "11.6 Driver", "arnold.html#autotoc_md76", null ],
      [ "11.67 Operator", "arnold.html#autotoc_md77", null ],
      [ "11.8 Shader Operator", "arnold.html#autotoc_md78", null ],
      [ "11.9 Geometry Procedural", "arnold.html#autotoc_md79", null ],
      [ "11.10 Loader", "arnold.html#autotoc_md80", null ]
    ] ],
    [ "Implementation in Vray", "vray.html", [
      [ "12.1 Camera", "vray.html#autotoc_md81", [
        [ "9.1 Standard attributes", "samples.html#autotoc_md56", null ],
        [ "9.2 Color and shading", "samples.html#autotoc_md58", null ],
        [ "9.3 Special material handling", "samples.html#autotoc_md60", null ],
        [ "9.4 Cryptomatte IDs", "samples.html#autotoc_md62", null ],
        [ "9.5 Arbitrary Output Variables (AOVs)", "samples.html#autotoc_md64", null ],
        [ "9.6 Construction pattern", "samples.html#autotoc_md65", null ],
        [ "10.1 Overview", "cryptomatte.html#autotoc_md66", null ],
        [ "10.2 Enabling Cryptomatte", "cryptomatte.html#autotoc_md67", null ],
        [ "10.2 Extracting IDs in the shader", "cryptomatte.html#autotoc_md68", null ],
        [ "10.4 Attaching IDs to render samples", "cryptomatte.html#autotoc_md69", null ],
        [ "10.5 Writing manifests", "cryptomatte.html#autotoc_md70", null ],
        [ "12.1.1 presenz_camera.h", "vray.html#autotoc_md82", null ],
        [ "12.1.2 presenz_camera.cpp", "vray.html#autotoc_md83", null ]
      ] ],
      [ "12.2 Intersection shader", "vray.html#autotoc_md84", [
        [ "12.2.1 presenz_intersection_shader.h", "vray.html#autotoc_md85", null ],
        [ "12.2.2 presenz_intersection_shader.cpp", "vray.html#autotoc_md86", null ]
      ] ],
      [ "12.3 Render output", "vray.html#autotoc_md87", [
        [ "12.3.1 presenz_render_output.h", "vray.html#autotoc_md88", null ],
        [ "12.3.2 presenz_render_output.cpp", "vray.html#autotoc_md89", null ]
      ] ]
    ] ],
    [ "Support", "support.html", null ],
    [ "C API and Python binding", "capi_python.html", null ],
    [ "SDK changelog", "changelog.html", null ],
    [ "Deprecated List", "deprecated.html", null ],
    [ "Modules", "modules.html", "modules" ],
    [ "Namespace Members", "namespacemembers.html", [
      [ "All", "namespacemembers.html", "namespacemembers_dup" ],
      [ "Functions", "namespacemembers_func.html", "namespacemembers_func" ],
      [ "Typedefs", "namespacemembers_type.html", null ],
      [ "Enumerations", "namespacemembers_enum.html", null ],
      [ "Enumerator", "namespacemembers_eval.html", null ]
    ] ],
    [ "Data Structures", "annotated.html", [
      [ "Data Structures", "annotated.html", "annotated_dup" ],
      [ "Data Structure Index", "classes.html", null ],
      [ "Class Hierarchy", "hierarchy.html", "hierarchy" ],
      [ "Data Fields", "functions.html", [
        [ "All", "functions.html", "functions_dup" ],
        [ "Functions", "functions_func.html", null ],
        [ "Variables", "functions_vars.html", null ],
        [ "Related Functions", "functions_rela.html", null ]
      ] ]
    ] ],
    [ "Files", "files.html", [
      [ "File List", "files.html", "files_dup" ],
      [ "Globals", "globals.html", [
        [ "All", "globals.html", null ],
        [ "Functions", "globals_func.html", null ],
        [ "Variables", "globals_vars.html", null ],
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
"_pz_all_8h.html",
"_pz_geometry_api_8h.html#gaf1dc4035b5c9c73beba5738800539f0e",
"capi_python.html#autotoc_md90",
"group___pz_app_logger.html#ga3a6b9f40512f584e0e4f1576f0036d24",
"group___render_sample.html#gac6d4b3917ec9e191eb9c4a28124ced49",
"struct_noz_point2.html#a835f1c0ce95dc492d8ea80e9592900ce",
"types_8h.html#a2327a82d65aadf63a9de949bccefacfb"
];

var SYNCONMSG = 'click to disable panel synchronisation';
var SYNCOFFMSG = 'click to enable panel synchronisation';