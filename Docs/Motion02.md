# Opening and dodge motion • v0.2 corrections

## Source and dependencies

[Motion02.cpp](../Source/EldermereTheAccursed/Private/Motion02.cpp) contains original timed skeletal tracks authored for this project. [JourneyOpening.cpp](../Source/EldermereTheAccursed/Private/JourneyOpening.cpp) stages the action at the actual trigger point. [BurialDress.cpp](../Source/EldermereTheAccursed/Private/BurialDress.cpp) fits the segmented [People02 wardrobe](People02.md) on the output skeleton. The local UE 5.9 template Manny Simple, MM_Idle and MF_Unarmed_Jog_Fwd remain the base dependencies prepared by [PrepareRig.ps1](../Scripts/PrepareRig.ps1). No new imported clips, external mocap, redistribution of template source or paid dependency.

The poseable component copies the evaluated source or Arcana gesture after the ordinary character tick. It blends changes of source in local bone space over 130 ms and layers component-space joint tracks on top. Arm directions, spine twist, head motion, pelvis drop and leg reach are independently timed. The two-link leg solve uses the current femur and shin lengths and restores ankle orientation. The output has no collision or root motion and carries the same inverse-reference wardrobe sockets and spine-mounted sack. The practice pawn does not install this layer.

## Forward and playback audit

The [People02 fit](People02.md) and local Saved/People02Pose.txt place the left shoulder at positive X, right shoulder at negative X and hands forward of the elbows along positive Y. Manny faces local +Y. The Farmer's capsule faces local +X and his mesh is yawed −90° relative to the capsule. The NPC skeletal component is the actor root. Its world yaw for direction D is yaw(D) − 90°, and its local +Y axis in world space is GetActorRightVector(). The old NPC +90° offset opposed the intended direction. Character creation retains a separate portrait orientation looking back toward the camera.

UE 5.9 USkeletalMeshComponent::PlayAnimation calls SetAnimation on the live single-node instance. Comparing the setup field AnimationData.AnimToPlay can restart a playing clip. Gait changes and blends inspect the live asset. Escort turns before advancing and reuses the Farmer's trail, with a short trailing gap. Jog phase rate follows measured displacement using the existing 415 cm/s calibration. The clip and ground contacts still need visual validation across corners and slopes.

## Review beats

| Time in scene | Action |
| --- | --- |
| Dawn, 21 s | Look up and shield eyes as the vignette brightens. Captions use the narration clock. |
| Ambush, 0–1.8 s | Threat approaches. The neighbour moves to intercept, turns and raises a guard. |
| 1.81–3.65 s | Sack detaches, drops and settles. The attacker winds up, strikes at 2.59 s and the neighbour buckles and falls. |
| 3.47–6.89 s | Attacker redirects to the Farmer and lunges. The Farmer recoils and throws up both arms. The existing effect fires once at 5.8 s. The attacker recoils and falls. |
| 6.55–10 s | The Farmer looks back, bends in shock and straightens into playable flight. Both fallen poses persist. |
| Arch, 3 s | Brace, lose footing, reach and kick as the floor drops. After successful travel the Farmer rises from a low crouch over 1.45 s. |
| Dodge | Directional low shoulder slip with a split stance, trailing arm and bent knees. The existing 0.21 s swept dash drives translation. Pose recovery continues to 0.36 s without extending input locks or invulnerability. |

## Verification still required

Review from the actual isometric camera at normal speed and both zoom limits, including a reverse approach, sharp turns, stops, casting into dodge, collision-limited dodges and interrupted scenes. Check contact at 2.59 s and 5.8 s, sack release, both bodies during flight, fall occlusion, arrival control restoration and wardrobe seams. Staging uses relative floor samples, fixed spacing and directional joint targets. There is no contact constraint between characters, authored finger motion, terrain-specific foot locking or cloth simulation. Clipping, foot drift, late turns and uneven-ground offsets remain review risks. Compilation, package and capture results belong in the combined development log. Owner visual acceptance remains open.
