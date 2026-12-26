#include "BakuVideo.h"
#include "Async/Async.h"
#include <atomic>
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include <dxgi1_4.h>
#include <pdh.h>
#include <pdhmsg.h>
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"

static FCriticalSection Lock; static FBakuVideo Last; static std::atomic<bool> bBusy{ false };
static void Ask()
{
	static IDXGIAdapter3* Card = nullptr; static PDH_HQUERY Query = nullptr; static PDH_HCOUNTER Counter = nullptr; static bool bTried = false; static DXGI_ADAPTER_DESC1 Desc = {}; FBakuVideo V;
	if (!bTried)
	{
		bTried = true; IDXGIFactory4* F = nullptr; if (SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory4), (void**)&F))) { IDXGIAdapter1* A = nullptr; for (UINT I = 0; F->EnumAdapters1(I, &A) == S_OK; I++) { DXGI_ADAPTER_DESC1 D; A->GetDesc1(&D); if (!(D.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) && D.DedicatedVideoMemory > Desc.DedicatedVideoMemory) { if (Card) Card->Release(); Card = nullptr; A->QueryInterface(__uuidof(IDXGIAdapter3), (void**)&Card); Desc = D; } A->Release(); } F->Release(); }
		if (Card && PdhOpenQueryW(nullptr, 0, &Query) == ERROR_SUCCESS) { const FString P = FString::Printf(TEXT("\\GPU Adapter Memory(luid_0x%08X_0x%08X_phys_0)\\Dedicated Usage"), (uint32)Desc.AdapterLuid.HighPart, (uint32)Desc.AdapterLuid.LowPart); if (PdhAddEnglishCounterW(Query, *P, 0, &Counter) != ERROR_SUCCESS) Counter = nullptr; }
	}
	if (!Card) return; DXGI_QUERY_VIDEO_MEMORY_INFO M = {}; if (FAILED(Card->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &M))) return;
	V.Card = int32(Desc.DedicatedVideoMemory >> 20); V.Mine = int32(M.CurrentUsage >> 20); V.Budget = int32(M.Budget >> 20); V.All = V.Mine;
	if (Counter && PdhCollectQueryData(Query) == ERROR_SUCCESS) { PDH_FMT_COUNTERVALUE C; if (PdhGetFormattedCounterValue(Counter, PDH_FMT_LARGE, nullptr, &C) == ERROR_SUCCESS) V.All = int32(C.largeValue >> 20); }
	FScopeLock L(&Lock); Last = V;
}
FBakuVideo FBakuVideo::Get() { if (!bBusy.exchange(true)) AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, [] { Ask(); bBusy = false; }); FScopeLock L(&Lock); return Last; }
#else
FBakuVideo FBakuVideo::Get() { return FBakuVideo(); }
#endif
