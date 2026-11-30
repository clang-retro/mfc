// msdadc.h - the OLE DB data conversion library: IDataConvert, which
// converts a value from one DBTYPE to another, and IDCInfo.
//
// Part of clang-retro MFC, an independent implementation of the MFC API.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef _WINPORT_MSDADC_H
#define _WINPORT_MSDADC_H

#include <oledb.h>

enum DBDATACONVERTENUM {
  DBDATACONVERT_DEFAULT = 0,
  DBDATACONVERT_SETDATABEHAVIOR = 0x1,
  DBDATACONVERT_LENGTHFROMNTS = 0x2,
  DBDATACONVERT_DSTISFIXEDLENGTH = 0x4,
  DBDATACONVERT_DECIMALSCALE = 0x8
};

typedef DWORD DCINFOTYPE;
enum DCINFOTYPEENUM { DCINFOTYPE_VERSION = 1 };
typedef struct tagDCINFO {
  DCINFOTYPE eInfoType;
  VARIANT vData;
} DCINFO;

__WINPORT_EXTERN_C const IID IID_IDataConvert, IID_IDCInfo;

#ifdef __cplusplus
interface IDataConvert : public IUnknown {
  STDMETHOD(DataConvert)(DBTYPE wSrcType, DBTYPE wDstType, DBLENGTH cbSrcLength, DBLENGTH* pcbDstLength,
                         void* pSrc, void* pDst, DBLENGTH cbDstMaxLength, DBSTATUS dbsSrcStatus,
                         DBSTATUS* pdbsStatus, BYTE bPrecision, BYTE bScale, DBDATACONVERT dwFlags) = 0;
  STDMETHOD(CanConvert)(DBTYPE wSrcType, DBTYPE wDstType) = 0;
  STDMETHOD(GetConversionSize)(DBTYPE wSrcType, DBTYPE wDstType, DBLENGTH* pcbSrcLength, DBLENGTH* pcbDstLength,
                               void* pSrc) = 0;
};

interface IDCInfo : public IUnknown {
  STDMETHOD(GetInfo)(ULONG cInfo, DCINFOTYPE rgeInfoType[], DCINFO** prgInfo) = 0;
  STDMETHOD(SetInfo)(ULONG cInfo, DCINFO rgInfo[]) = 0;
};
#else
typedef struct IDataConvert IDataConvert;
typedef struct IDCInfo IDCInfo;
#endif

WINPORT_UUIDOF(IDataConvert)
WINPORT_UUIDOF(IDCInfo)

#endif
