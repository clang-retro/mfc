// afxcustomizeimpl.h - what the Customize window's source files share:
// the IDs of its controls.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef __AFXCUSTOMIZEIMPL_H__
#define __AFXCUSTOMIZEIMPL_H__

// The controls of the Commands, Toolbars and Tools pages.
enum {
  kListID = 100,
  kNewID = 101,
  kRenameID = 102,
  kDeleteID = 103,
  kResetID = 104,
  kLabelsID = 105,
  kToolbarsLabelID = 106,
  kCategoriesLabelID = 110,
  kCategoriesID = 111,
  kCommandsLabelID = 112,
  kCommandsID = 113,
  kCommandsHintID = 114,
  kTabsID = 120,
  kToolsLabelID = 130,
  kToolsListID = 131,
  kToolCommandLabelID = 132,
  kToolCommandID = 133,
  kToolArgumentsLabelID = 134,
  kToolArgumentsID = 135,
  kToolDirLabelID = 136,
  kToolDirID = 137,

  // The Keyboard page.
  kKeyCategoryLabelID = 140,
  kKeyCategoryID = 141,
  kKeyCommandsLabelID = 142,
  kKeyCommandsID = 143,
  kKeyCurrentLabelID = 144,
  kKeyCurrentID = 145,
  kKeyNewLabelID = 146,
  kKeyNewID = 147,
  kKeyAssignID = 148,
  kKeyRemoveID = 149,
  kKeyResetAllID = 150,

  // The Menu page.
  kMenuFrameLabelID = 160,
  kMenuFrameResetID = 161,
  kMenuContextLabelID = 162,
  kMenuContextID = 163,
  kMenuContextResetID = 164,
  kMenuAnimLabelID = 165,
  kMenuAnimID = 166,
  kMenuShadowsID = 167,

  // The Mouse page.
  kMouseViewsLabelID = 170,
  kMouseViewsID = 171,
  kMouseCommandLabelID = 172,
  kMouseCommandID = 173,

  // The Options page.
  kOptMenusLabelID = 180,
  kOptFullMenusID = 181,
  kOptResetUsageID = 182,
  kOptOtherLabelID = 183,
  kOptLargeIconsID = 184,
  kOptTipsID = 185,
  kOptTipKeysID = 186
};

#endif  // __AFXCUSTOMIZEIMPL_H__
