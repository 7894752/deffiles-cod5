NVIDIA nvDXT texture library, as statically linked into the light and material converters.

No source of this library revision is public. The .cpp and .h files here are reconstructions
of its objects; each file names its base text where one exists (NVIDIA SDK 4 nvImageLib,
Paul Heckbert's zoom, Wu's colour quantiser, the VQ package). light.dll and material.dll are linked
with the same mid-2005 revision, which is close to the public 7.83 package but not equal to it.

NV_Common.h is NVIDIA's public NVSDK Common/include/NV_Common.h with three code changes of the
library revision: it includes NV_Error.h, defines a file-static gbNVCReportReleaseInfo flag
(present in every object of the library), and SAFE_DELETE reports through FMsg when that flag
is set.
