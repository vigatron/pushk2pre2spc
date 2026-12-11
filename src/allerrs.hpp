#pragma once

/// @brief Application exit codes.
enum enErr {
  enErr_ok = 0,
  enErr_unk,
  enErr_srcfile_missed,
  enErr_srcfile_bounds,
  enErr_file_too_big,
  enErr_statfile_failed,
  enErr_srcfile_io,
  enErr_statfile_self
};
