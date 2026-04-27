
#pragma once

#include "Engine/AssetManager.h"
#include "Templates/SubclassOf.h"
#include "XFRPGGameData.h"


#include "XFRPGAssetManager.generated.h"

class UPrimaryDataAsset;
class UXFRPGGameData;
class UXFRPGItem;
/**
 * UXFRPGAssetManager
 *
 *	Game implementation of the asset manager that overrides functionality and stores game-specific types.
 *	It is expected that most games will want to override AssetManager as it provides a good place for game-specific loading logic.
 *	This class is used by setting 'AssetManagerClassName' in DefaultEngine.ini.
 */
UCLASS(Config = Game)
class XFRPG_API UXFRPGAssetManager : public UAssetManager
{
	GENERATED_BODY()

public:

	UXFRPGAssetManager();


	virtual void StartInitialLoading() override;


	/** Static types for items */
	static const FPrimaryAssetType	PotionItemType;
	static const FPrimaryAssetType	TokenItemType;
	static const FPrimaryAssetType	EquipmentItemType;

	// Returns the AssetManager singleton object.
	static UXFRPGAssetManager& Get();

	// Returns the subclass referenced by a TSoftClassPtr.  This will synchronously load the asset if it's not already loaded.
	template<typename AssetType>
	static TSubclassOf<AssetType> GetSubclass(const TSoftClassPtr<AssetType>& AssetPointer, bool bKeepInMemory = true);


	const UXFRPGGameData& GetGameData();

	/**
	* Synchronously loads an RPGItem subclass, this can hitch but is useful when you cannot wait for an async load
	* This does not maintain a reference to the item so it will garbage collect if not loaded some other way
	*
	* @param PrimaryAssetId The asset identifier to load
	* @param bDisplayWarning If true, this will log a warning if the item failed to load
	*/
	UXFRPGItem* ForceLoadItem(const FPrimaryAssetId& PrimaryAssetId, bool bLogWarning = true);

protected:

	/**
	 * 获取或加载指定类型的游戏数据对象
	 *
	 * 该函数首先尝试从缓存中查找指定类型的游戏数据，如果找不到则执行阻塞式加载。
	 * 主要用于游戏数据的懒加载机制，避免一次性加载所有数据造成性能问题。
	 *
	 * @param DataPath 软对象指针，指向需要加载的游戏数据资产路径
	 *
	 * @return 返回指定类型的GameDataclass引用，确保调用者能获取到有效的游戏数据对象
	 */
	template <typename GameDataClass>
	const GameDataClass& GetOrLoadTypedGameData(const TSoftObjectPtr<GameDataClass>& DataPath)
	{

		// 尝试从游戏数据映射表中查找已加载的数据
		if (TObjectPtr<UPrimaryDataAsset> const* pResult = GameDataMap.Find(GameDataClass::StaticClass()))
		{
			// 如果找到则直接返回转换后的数据对象
			return *CastChecked<GameDataClass>(*pResult);

		}


		// 执行阻塞式加载，当数据不存在时加载指定路径的游戏数据
		return *CastChecked<const GameDataClass>(LoadGameDataOfClass(GameDataClass::StaticClass(), DataPath, GameDataClass::StaticClass()->GetFName()));
	}

	UPrimaryDataAsset* LoadGameDataOfClass(TSubclassOf<UPrimaryDataAsset> DataClass, const TSoftObjectPtr<UPrimaryDataAsset>& DataClassPath, FPrimaryAssetType PrimaryAssetType);


	static UObject* SynchronousLoadAsset(const FSoftObjectPath& AssetPath);


	static bool ShouldLogAssetLoads();

	// Thread safe way of adding a loaded asset to keep in memory.
	void AddLoadedAsset(const UObject* Asset);




protected:

	// Global game data asset to use.
	UPROPERTY(Config)
	TSoftObjectPtr<UXFRPGGameData> XFRPGGameDataPath;

	// Loaded version of the game data
	UPROPERTY(Transient)
	TMap<TObjectPtr<UClass>, TObjectPtr<UPrimaryDataAsset>> GameDataMap;


private:

	// Assets loaded and tracked by the asset manager.
	UPROPERTY()
	TSet<TObjectPtr<const UObject>> LoadedAssets;

	// Used for a scope lock when modifying the list of load assets.
	FCriticalSection LoadedAssetsCritical;

};

/**
 * @brief 获取指定资源指针对应的子类对象
 *
 * 该函数用于从软引用资源指针中加载并获取对应的 UClass 子类对象。
 * 如果资源尚未加载，则会同步加载该资源。可选择是否将加载的资源保持在内存中。
 *
 * @tparam AssetType 资源类型模板参数，必须是 UClass 的子类
 * @param AssetPointer 指向资源的软引用指针
 * @param bKeepInMemory 是否将加载的资源保持在内存中的标志
 * @return TSubclassOf<AssetType> 加载成功的子类对象，如果加载失败则返回空
 */
template<typename AssetType>
TSubclassOf<AssetType> UXFRPGAssetManager::GetSubclass(const TSoftClassPtr<AssetType>& AssetPointer, bool bKeepInMemory)
{
	TSubclassOf<AssetType> LoadedSubclass;

	//根据传入的资源软引用指针获取对应的资源路径
	const FSoftObjectPath& AssetPath = AssetPointer.ToSoftObjectPath();

	// 检查资源路径是否有效
	if (AssetPath.IsValid())
	{
		//获取资源软引用指针对应的资源对象
		LoadedSubclass = AssetPointer.Get();

		// 如果资源未加载，则进行同步加载
		if (!LoadedSubclass)
		{
			LoadedSubclass = Cast<UClass>(SynchronousLoadAsset(AssetPath));
			// 确保加载的资源对象有效
			ensureAlwaysMsgf(LoadedSubclass, TEXT("Failed to load asset class [%s]"), *AssetPointer.ToString());
		}

		// 如果资源加载成功且需要保持在内存中，则将其添加到已加载资源列表
		if (LoadedSubclass && bKeepInMemory)
		{
			// Added to loaded asset list.
			Get().AddLoadedAsset(Cast<UObject>(LoadedSubclass));
		}
	}

	return LoadedSubclass;
}