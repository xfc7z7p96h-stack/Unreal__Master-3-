#pragma once

#include "CoreMinimal.h"
#include "ShotGun.generated.h"


UCLASS(Blueprintable)
class UShotGun : public UObject
{
	GENERATED_BODY()
public:
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ShotGunState")
	int32 PelletCount;
	
	UPROPERTY(EditAnywhere,BlueprintReadOnly, Category = "ShotGunState")
	float Range;
	
	UPROPERTY(EditAnywhere,BlueprintReadOnly, Category = "ShotGunState")
	float SpreadAngle;
	
	UPROPERTY(EditAnywhere,BlueprintReadOnly, Category = "ShotGunState")
	float Damage;
};
