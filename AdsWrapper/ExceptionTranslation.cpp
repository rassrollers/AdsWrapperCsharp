#include "pch.h"
#include "ExceptionTranslation.h"
#include "ManagedAdsException.h"

#include <stdexcept>
#include "AdsException.h"   // The native AdsException of the ADS library

using namespace System;

namespace AdsWrapper
{
    Exception^ ToManagedException(const std::exception& ex)
    {
        if (const auto adsError = dynamic_cast<const ::AdsException*>(&ex)) {
            const int errorCode = static_cast<int>(adsError->errorCode);
            return gcnew AdsException(errorCode,
                String::Format("ADS operation failed with error code {0} (0x{0:X}).", errorCode));
        }

        String^ message = gcnew String(ex.what());
        if (dynamic_cast<const std::invalid_argument*>(&ex)) {
            return gcnew ArgumentException(message);
        }
        if (dynamic_cast<const std::logic_error*>(&ex)) {
            return gcnew InvalidOperationException(message);
        }
        return gcnew Exception(message);
    }
}
