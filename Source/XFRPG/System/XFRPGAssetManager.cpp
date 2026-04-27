#include "XFRPGAssetManager.h"

#include "XFRPGLogChannels.h"

#include"XFRPGItem.h"


#include "AbilitySystemGlobals.h"



const FPrimaryAssetType	UXFRPGAssetManager::PotionItemType = TEXT("Potion");
const FPrimaryAssetType	UXFRPGAssetManager::TokenItemType = TEXT("Token");
const FPrimaryAssetType	UXFRPGAssetManager::EquipmentItemType = TEXT("Equipment");


UXFRPGAssetManager::UXFRPGAssetManager()
	:Super()
{
}

void UXFRPGAssetManager::StartInitialLoading()
{
	Super::StartInitialLoading();
	//TODO
	UAbilitySystemGlobals::Get().InitGlobalData();

}

UXFRPGAssetManager& UXFRPGAssetManager::Get()
{
	check(GEngine);

	if (UXFRPGAssetManager* Singleton = Cast<UXFRPGAssetManager>(GEngine->AssetManager))
	{
		return *Singleton;
	}


	UE_LOG(LogXFRPG, Fatal, TEXT("Invalid AssetManagerClassName in DefaultEngine.ini.  It must be set to LyraAssetManager!"));

	// Fatal error above prevents this from being called.
	return *NewObject<UXFRPGAssetManager>();


}

const UXFRPGGameData& UXFRPGAssetManager::GetGameData()
{

	return GetOrLoadTypedGameData<UXFRPGGameData>(XFRPGGameDataPath);
}

/**
 * 强制加载指定ID的RPG物品资源
 *
 * @param PrimaryAssetId 要加载的物品的主资产ID
 * @param bLogWarning 当加载失败时是否记录警告日志
 * @return 返回加载成功的UXFRPGItem对象指针，如果加载失败则返回nullptr
 */
UXFRPGItem* UXFRPGAssetManager::ForceLoadItem(const FPrimaryAssetId& PrimaryAssetId, bool bLogWarning)
{
	// 获取物品资源的路径
	FSoftObjectPath ItemPath = GetPrimaryAssetPath(PrimaryAssetId);

	// 执行同步加载操作，可能会导致游戏卡顿
	UXFRPGItem* LoadedItem = Cast<UXFRPGItem>(ItemPath.TryLoad());

	// 如果需要记录警告且加载失败，则输出错误日志
	if (bLogWarning && LoadedItem == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to load item for identifier %s!"), *PrimaryAssetId.ToString());
	}

	return LoadedItem;
}

/**
 * 加载指定类型的主数据资产（Primary Data Asset）。
 *
 * 此函数根据传入的数据类和软引用路径加载游戏数据，并将其缓存到本地映射中。在编辑器环境下会同步加载，
 * 在运行时则使用异步方式加载资源以提升性能。
 *
 * @param DataClass         要加载的游戏数据类类型（TSubclassOf<UPrimaryDataAsset>）
 * @param DataClassPath     指向该数据资产的软对象指针（TSoftObjectPtr<UPrimaryDataAsset>）
 * @param PrimaryAssetType  主资产类型，用于标识要加载的资源类别（FPrimaryAssetType）
 * @return                  返回已加载的 UPrimaryDataAsset 实例，如果失败将触发致命错误
 */
UPrimaryDataAsset* UXFRPGAssetManager::LoadGameDataOfClass(TSubclassOf<UPrimaryDataAsset> DataClass, const TSoftObjectPtr<UPrimaryDataAsset>& DataClassPath, FPrimaryAssetType PrimaryAssetType)
{
	UPrimaryDataAsset* Asset = nullptr;

	// 声明一个作用域计数器离开作用域自动停止，用于统计“加载游戏数据对象”的耗时（性能计时器）
	DECLARE_SCOPE_CYCLE_COUNTER(TEXT("Loading GameData Object"), STAT_GameData, STATGROUP_LoadTime);

	// 只有当路径有效时才进行加载操作
	if (!DataClassPath.IsNull())
	{

#if WITH_EDITOR
		// 编辑器下显示进度条任务提示正在加载的游戏数据
		FScopedSlowTask SlowTask(0, FText::Format(NSLOCTEXT("XFRPGEditor", "BeginLoadingGameDataTask", "Loading GameData {0}"), FText::FromName(DataClass->GetFName())));
		const bool bShowCancelButton = false;
		const bool bAllowInPIE = true;
		SlowTask.MakeDialog(bShowCancelButton, bAllowInPIE);
#endif

		// 记录日志：开始加载指定路径的游戏数据
		UE_LOG(LogXFRPG, Log, TEXT("Loading GameData: %s ..."), *DataClassPath.ToString());

		// 使用宏记录本次加载所花费的时间
		SCOPE_LOG_TIME_IN_SECONDS(TEXT("    ... GameData loaded!"), nullptr);

		// 根据是否处于编辑器环境决定采用同步或异步加载策略
		if (GIsEditor)
		{
			// 编辑器模式下强制同步加载主资产并同时异步加载相关依赖项
			Asset = DataClassPath.LoadSynchronous();
			LoadPrimaryAssetsWithType(PrimaryAssetType);
		}
		else
		{
			// 非编辑器环境下通过流式处理器异步加载资源
			TSharedPtr<FStreamableHandle> Handle = LoadPrimaryAssetsWithType(PrimaryAssetType);
			if (Handle.IsValid())
			{
				// 等待加载完成（立即返回不阻塞）
				Handle->WaitUntilComplete(0.0f, false);

				// 获取已经加载好的资产实例
				Asset = Cast<UPrimaryDataAsset>(Handle->GetLoadedAsset());
			}
		}
	}

	// 若成功加载了资产，则将其加入本地缓存映射表中
	if (Asset)
	{
		GameDataMap.Add(DataClass, Asset);
	}
	else
	{
		// 如果未能成功加载资产，输出致命错误信息并终止程序执行
		UE_LOG(LogXFRPG, Fatal, TEXT("Failed to load GameData asset at %s. Type %s. This is not recoverable and likely means you do not have the correct data to run %s."), *DataClassPath.ToString(), *PrimaryAssetType.ToString(), FApp::GetProjectName());
	}

	// 返回最终加载成功的资产实例
	return Asset;
}
/**
 * 同步加载指定路径的资源对象
 *
 * @param AssetPath 要加载的资源的软对象路径
 * @return 加载成功的UObject对象指针，如果加载失败或路径无效则返回nullptr
 */
UObject* UXFRPGAssetManager::SynchronousLoadAsset(const FSoftObjectPath& AssetPath)
{
	// 检查资源路径是否有效
	if (AssetPath.IsValid())
	{
		TUniquePtr<FScopeLogTime> LogTimePtr;

		// 如果需要记录资源加载时间，则创建日志计时器
		if (ShouldLogAssetLoads())
		{
			LogTimePtr = MakeUnique<FScopeLogTime>(*FString::Printf(TEXT("Synchronously loaded asset [%s]"), *AssetPath.ToString()), nullptr, FScopeLogTime::ScopeLog_Seconds);
		}

		// 优先使用资产管理器进行同步加载
		if (UAssetManager::IsInitialized())
		{
			return UAssetManager::GetStreamableManager().LoadSynchronous(AssetPath, false);
		}

		// 如果资产管理器尚未初始化，则使用TryLoad方法加载资源
		return AssetPath.TryLoad();
	}

	return nullptr;
}

bool UXFRPGAssetManager::ShouldLogAssetLoads()
{
	static bool bLogAssetLoads = FParse::Param(FCommandLine::Get(), TEXT("LogAssetLoads"));
	return bLogAssetLoads;
}

void UXFRPGAssetManager::AddLoadedAsset(const UObject* Asset)
{
	if (ensureAlways(Asset))
	{
		FScopeLock LoadedAssetsLock(&LoadedAssetsCritical);
		LoadedAssets.Add(Asset);
	}
}
