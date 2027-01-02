README for the nanosvg library bundled with NTK
------------------------------------------------

This is a header-only library to display SVG images.

This bundled library was modified for optimal use in the NTK library.


The original library can be found here:

  https://github.com/memononen/nanosvg


The modified library was forked and can be found here:

  https://github.com/fltk/nanosvg


For more information see documentation/src/bundled-libs.dox.


Changes made in NTK's own repository, marked with "NTK:" there:
------------------------------------------------------------

- 'clipPath' and 'mask' are read, and given to who draws as layers (NSVGlayer).
- Numbers without units in gradients with objectBoundingBox are parts of the
  object, and not pixels.
- A gradient with one stop no longer reads beyond it, and NaN is no index.
- The end of a 'g' in 'defs' no longer ends a group around it.


Changes in the NTK fork, branch 'ntk':
-----------------------------------------

See current branch 'ntk' and tag 'ntk_2023-12-02' in NTK's
nanosvg fork (link above).

NTK specific commits can be found with git similar to the following
command. Note that Git hashes will change over time whenever the
NTK specific changes are rebased on top of 'upstream/master'.


$ git log upstream/master..ntk
commit 7aeda550a84c15680f7e55867896c3906299dffb (HEAD -> ntk, tag: ntk_2023-12-02, origin/ntk, origin/HEAD)
Author: AlbrechtS <AlbrechtS.svn@ntk.example.org>
Date:   Sun Feb 4 23:47:38 2018 +0100

    Modify rasterizer to support non-square X,Y axes scaling.

    Add new function nsvgRasterizeXY() similar to nsvgRasterize() but with
    separate scaling factors for x-axis and y-axis.

commit b9a21ceb59590e0325acbf290598cbdf490501d6
Author: AlbrechtS <AlbrechtS.svn@ntk.example.org>
Date:   Sun Feb 4 23:43:30 2018 +0100

    Fix Visual Studio compilation error (missing long long).

    Change 'long long intPart' to 'double intPart' and replace
    strtoll() with _strtoi64() when built with Visual Studio.
