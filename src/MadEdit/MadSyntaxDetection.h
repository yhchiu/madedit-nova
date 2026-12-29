#pragma once

class MadSyntax;
class wxFileName;

// The caller owns the syntax. Only inspect bytes already available on open.
MadSyntax *MadDetectSyntax(const wxFileName &file, unsigned char *prefix = nullptr, int size = 0,
                           bool truncated = false);
