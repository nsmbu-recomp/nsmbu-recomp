# Frame rate delta time

This page tracks the guest frame loop and the **Frame rate delta time** option.
Addresses are USA 1.3.0.

Player frame-rate settings stay on [Higher frame rates](frame-rate.md).
The in-between picture path stays on [Frame rate](../developer/framerate.md).

## Port option

**Settings → Graphics → Frame rate** has **Frame rate delta time** beside the earlier choices.
That option follows the display refresh rate.
Each picture runs one game step.
Interpolation stays off.
The host scales player gravity, acceleration, and the position step before collision, then scales the other actors and the course camera by the measured frame time times 60, so the game keeps its original speed.
`FrameCtrl::play` and `FrameCtrl::checkFrame` use that same fraction, so model animations keep the original speed.
The course timer still ticks at 60 Hz.
When the refresh rate is unknown, the rate is 60.
The saved key is `fpsTrue`.
`NSMBU_TRUE_FPS=1` starts the option for that run.

The earlier 30, 60, 120, 144, 165, 240, Match display, and Custom choices stay.
Those higher caps still keep guest logic at 60 steps a second and draw extra pictures between those steps.

## What the interpolation path does

On the interpolation choices, guest logic stays at 60 steps a second.
A present cap above 60 draws extra pictures between those steps.
`hook_029C52CC` wraps `ApplicationFramework::procCalc_`.
`hook_029C4FE4` wraps `ApplicationFramework::procDraw_`.
Those hooks live in `runtime/src/hooks/interp.cpp`.
The hook list is `recomp/hooks/interpolation.ini`.

Retail never changes the calc rate.
`ApplicationFramework` stores `mProcCalcRate` 1 at `+0x38C` and `mProcCalcRateCounter` 0 at `+0x390`.
The only store to `+0x38C` in the USA 1.3.0 RPX is the constructor at `0x029C4DB4`.

The 60 Hz lock is `sead::GameFrameworkCafe::waitForNextFrame_` at `0x02A03748`.
When `mArg.wait_vblank` at `this+0x48` is set, that function waits until the flip count catches the swap count.
`GX2SetSwapInterval` is called once, from `initializeGraphicsSystem` at `0x02A02464`.
Vendored `setVBlankWaitInterval` has no separate retail body.
The `GameFrameworkCafe` vtable slot for `getMethodLogicalFrameBuffer` points at the shared stub `0x02AFA5E8`.
The vendored body in `seadGameFrameworkCafe.cpp` has no matching retail function.

## Retail frame order

`ApplicationFramework::run` at `0x029C4F74` calls `ProcUIInit` with `ProcUISaveCallback` at `0x029C4EB8`, then `sead::Framework::run` at `0x029FF098`.
`ProcUISaveCallback` loads `SaveMgr` from `0x101E7DA4`.
When that pointer is set, it builds a 100 ms `TickSpan` once and sleeps while `isSaving()` is true.
`isSaving()` is true when `mStatus` at `+0x14` is `cStatus_Writing` or `_30` at `+0x30` is not `-1`.
The callback then calls `OSSavesDone_ReadyToRelease`.
`Framework::run` at `0x029FF098` calls virtual `initRun_`, creates an `ExpHeap` named `sead::MethodTreeMgr`, calls virtual `createMethodTreeMgr_`, adjusts that heap, then initializes `TaskMgr`.
`TaskMgr::InitializeArg` defaults to prepare stack `0x8000` and priority `-1`.
`RunArg.prepare_stack_size` overrides the stack when it is not 0.
`RunArg.prepare_priority` overrides the priority when it is not `-1`.
`Framework::run` then calls virtual `runImpl_`.
`GameFrameworkCafe::initRun_` at `0x02A03938` is an empty return.
The vendored override is that same empty body, now Address-tagged.

`sead::GameFrameworkCafe::runImpl_` at `0x02A02EB4` calls `waitStartDisplayLoop_`, stores the current time in `mLastFrameBegin` at `+0x78`, then calls `mainLoop_`.
`mainLoop_` at `0x02A02F48` calls `procFrame_` in a loop.

`procFrame_` at `0x02A031A0` runs this order under the graphics draw lock:

1. `TaskMgr::afterCalc`
2. virtual `procDraw_`
3. virtual `procCalc_`
4. virtual `procReset_`
5. virtual `swapBuffer_` and `gpuMesureEnd_`, unless `mFlag` bits 0 and 1 are both set
6. unlock
7. store `mFrameSpan` and refresh `mLastFrameBegin`
8. virtual `waitForNextFrame_`

`ApplicationFramework` replaces the `GameFrameworkCafe` vtable at `this+0x24`.
The game vtable is `0x10185280`.

## Calc rate

`ApplicationFramework::procCalc_` at `0x029C52CC` is the game rate control.

A positive `mProcCalcRate` clears the render manager, runs `GameFrameworkCafe::procCalc_`, then calls `getRootMethodTreeNode(1)->call()` for each extra pass while the index is less than the rate.
`getRootMethodTreeNode` at `0x029FD620` returns `mAppCalcNode` for type 1.
That node sits at `this+0xE8`.
Type 0 returns `mSysCalcNode`.
Type 2 returns the sys draw node for `mSysDrawScreen`.
Type 3 returns the app draw node for `mAppDrawScreen`.
Type 4 returns the app-final draw node for `mAppDrawScreen`.
Types 5 through 10 return the fixed top or bottom sys, app, or app-final draw node.
Any other type returns null.
A non-positive rate increments `mProcCalcRateCounter` and returns early until the counter reaches `-rate`.
After the calc path, the function calls `LayerMgr::calcDL` and `ApplicationFramework::calc_` when `LayerMgr` exists.

`GameFrameworkCafe::procCalc_` at `0x02A036B8` calls `TaskMgr::beforeCalc`, casts `mMethodTreeMgr` to `DualScreenMethodTreeMgr`, then calls `calc`.
Retail reaches `calc` through the thunk at `0x029FD93C`, which adds `0x40` and branches to `MethodTreeNode::call` at `0x029FF618`.
The landed `calc` body is `mRootCalcNode.call()`.
`MethodTreeMgr` is `0x40` bytes, so `mRootCalcNode` sits at `this+0x40`.

## Draw path

`ApplicationFramework::procDraw_` at `0x029C4FE4` draws TV, then GamePad.
It samples GPU cycles, binds the default framebuffer when present, and calls `drawTop` and `drawBtm`.
It does not clear the framebuffers.
`GameFrameworkCafe::drawTV_` and `drawDRC_` do clear, with method types 6 and 9.

`drawTop` at `0x029FD944` calls `mTopRootDrawNode.call()`.
That node sits at `this+0x13C`.
`drawBtm` at `0x029FD94C` calls `mBtmRootDrawNode.call()`.
That node sits at `this+0x28C`.

## DualScreen constructor

`sead::GameFrameworkCafe::createMethodTreeMgr_` at `0x02A02F0C` allocates `0x3E4` bytes and calls `DualScreenMethodTreeMgr` at `0x029FC8BC`.
The constructor builds `MethodTreeMgr`, then eleven `MethodTreeNode` members with the tree `CriticalSection`.
`MethodTreeMgr` is `0x40` bytes and each node is `0x54` bytes, so the nodes run from `mRootCalcNode` at `+0x40` through `mBtmAppDrawFinalNode` at `+0x388`.

It stores `mSysDrawScreen` `cScreen_Btm` at `+0x3DC` and `mAppDrawScreen` `cScreen_Top` at `+0x3E0`.
`createMethodTreeMgr_` then writes `cScreen_Top` over `mSysDrawScreen`.

Each node gets a `sead::` name: `RootCalc`, `SysCalc`, `AppCalc`, `TopRootDraw`, `TopSysDraw`, `TopAppDraw`, `TopAppDrawFinal`, `BtmRootDraw`, `BtmSysDraw`, `BtmAppDraw`, and `BtmAppDrawFinal`.
`mRootCalcNode` takes `mSysCalcNode` then `mAppCalcNode`.
`mTopRootDrawNode` takes `mTopAppDrawNode`, then `mTopAppDrawFinalNode`, then `mTopSysDrawNode`.
`mBtmRootDrawNode` takes `mBtmAppDrawNode`, then `mBtmAppDrawFinalNode`, then `mBtmSysDrawNode`.
The eight leaf nodes get `cPause_None`.
The three root nodes get `cPause_Both`.

## Method tree call

`sead::MethodTreeNode::call` at `0x029FF618` locks the tree mutex, walks the node, then unlocks.
`callRecursive_` at `0x029FF588` invokes `mDelegateHolder` at `+0x2C` when `cPause_Self` is clear.
When `cPause_Child` is clear, it walks children through the tree node at `+0x04` and each child's next pointer at `+0x08`.
`mPauseFlag` is at `+0x44`.
`lock_` is `0x029FF410`.
`unlock_` is `0x029FF420`.
Both already have readable C++ bodies in `seadMethodTree.cpp`, without Address comments.

The landed `call` body is `lock_()`, then `callRecursive_()`, then `unlock_()`.

## Method attach

`sead::DualScreenMethodTreeMgr::attachMethod` at `0x029FD520` hangs a node on one of the calc or draw anchors.
A type above 10 returns without attaching.
Type 0 attaches to `mSysCalcNode` at `+0x94`.
Type 1 attaches to `mAppCalcNode` at `+0xE8`.
Types 2, 3, and 4 pick the top or bottom node from `mSysDrawScreen` or `mAppDrawScreen` and attach at the front.
A screen value other than Top or Bottom skips the attach.
Types 5 through 10 attach to the fixed top or bottom sys, app, or app-final draw node at the back.

`sead::MethodTreeNode::pushBackChild_` at `0x029FF490` and `pushFrontChild_` at `0x029FF50C` lock the parent, detach the child subtree, copy the parent `CriticalSection` onto the child, walk `attachMutexRec_` at `0x029FF3A0` over any existing child subtree, then call `TreeNode::pushBackChild` or `pushFrontChild`.
`mCriticalSection` is at `+0x3C`.
`lock_` loads that same field.

## Pause

`ApplicationFramework::waitStartDisplayLoop_` ends with `pauseAll(false)`.
`sead::DualScreenMethodTreeMgr::pauseAll` at `0x029FD6F8` sets the pause flag on `mRootCalcNode`, `mTopRootDrawNode`, and `mBtmRootDrawNode`.
A true argument writes `cPause_Both`.
A false argument writes `cPause_None`.
Each node uses `setPauseFlag`: lock, optional `mPauseEventDelegate` at `+0x48`, store `mPauseFlag` at `+0x44`, then unlock.
`sead::DualScreenMethodTreeMgr::pauseAppCalc` at `0x029FD890` applies the same flag write to `mAppCalcNode` at `+0xE8` only.

## Task calc

`sead::TaskMgr::beforeCalc` is a thunk at `0x02A01678` to the body at `0x02A0144C`.
The body try-locks `mCriticalSection` at `TaskMgr+0x10` and returns if that lock fails.
It then reads `mTaskCreateContextMgr` at `+0xA8` and returns after unlock when the create queue is empty.

The first queued `TaskCreateContext` comes from the queue node at context `+0x94`.
`TaskBase::CreateArg` starts at context `+4` and is `0x80` bytes.
When context `+0` is null, the body zeros the stack word at `+0x14` and the four bytes at `+0x10`, then calls `prepareCreateFromContext_` at `0x02A00DF8` and `completeCreateFromContext_` at `0x02A00FCC`.
The create path then copies the created task name string into each non-null root-heap name and calls `changeTaskState_` at `0x02A0099C` with `cPrepare`.

When context `+0` already holds a task, the body requires `mState` `cPrepareDone` and then changes that task to `cRunning`.
If `CreateArg.created_task` is set, it stores the task through that pointer.
It walks the attach list at context `+0x84` and, for each non-null object at holder `+0x20`, calls vtable slot `+0xC` with that object and the parent task.
It then erases the queue node, stores `0x101904A0` on the attach list, and walks the same list for heap disposers.
A holder whose byte at `+0x38` is set clears the nested manager at `+0x1C` when that pointer is set, unlinks the node at `+0x10`, and decrements the nested queue count.
The flag byte is cleared afterward.
The finished context is then linked onto the manager free list at `+0xC`.

`sead::TaskMgr::afterCalc` is a thunk at `0x02A0183C` to the body at `0x02A01730`.
The body calls `mCalcDestructionTreeNode.call()` at `TaskMgr+0x14C`, then try-locks `mCriticalSection`.
A failed try-lock returns without unlocking.
A successful lock walks `mPrepareDoneList` at `+0x60`.
The walk saves the next node before it tests `mInternalFlag` bit 0 and calls `destroyable_` at `0x02A0167C`.
When that check passes, the walk calls `changeTaskState_` with `cDestroyable`.
The body then drains `mDestroyableList` at `+0x84`.
For each task it calls the `TaskBase` vtable at `task+0x70`, slots `+0x8C` and `+0x94`, with the task as `this`.
Those slots are `detachCalcImpl` and `detachDrawImpl`.
It then calls `TreeNode::detachAll` at `0x029F24DC` and `doDestroyTask_` at `0x02A00CA4`, and reloads the destroyable-list head after each destroy.
Unlock runs only after that successful lock path.
`destroyable_` locks `mCriticalSection`, requires `mInternalFlag` bits 0 and 1 and `mState` `cRunning`, then rechecks the first child at `task+4` after each recursive call.
The landed `afterCalc` body calls `mCalcDestructionTreeNode.call()`, returns when `tryLock` fails, walks `mPrepareDoneList` with `robustIterator`, then drains `mDestroyableList` with `detachCalcImpl`, `detachDrawImpl`, `detachAll`, and `doDestroyTask_`.
The landed `destroyable_` body uses `while (task->child() != nullptr)` and rechecks `task->child()->val()` after each recursive call.

`sead::TaskMgr::prepareCreateFromContext_` at `0x02A00DF8` copies `CreateArg` word `+0x58` into stack `+0x14`, then locks `mCriticalSection` at `TaskMgr+0x10`.
It walks `HeapMgr` root-heap slots.
Each slot reads `HeapPolicy` at `CreateArg+8 + i*0x14`.
When the live root-heap count is less than or equal to `i`, the walk uses policy 0.
`dont_create` at policy `+0x12` stores a null heap.
Otherwise the parent is `policy.parent`, else `mHeapArray.mHeaps[i]` at `TaskMgr+0x90`, else the parent task heap at `+0x44`.
`temporary` at `+0x11` selects reverse heap direction.
When `create_slack` is 0 or `size` is not 0, the walk calls `ExpHeap::create` with that size and the name `TaskHeap`.
When `create_slack` is not 0 and `size` is 0, it creates `getMaxAllocatableSize(4) - create_slack` only when that difference is positive.
The created heap, or null, is stored in stack slot `i`.
The function unlocks `mCriticalSection` before return.
The landed body snapshots `HeapMgr::getRootHeapNum()`, locks `mCriticalSection`, picks `mPolicies[i]` or `mPolicies[0]` from the live count, and creates `"TaskHeap"` heaps on that path.

`sead::TaskMgr::completeCreateFromContext_` at `0x02A00FCC` locks `mCriticalSection` at `TaskMgr+0x10`.
It loads the primary heap from stack slot `mCreateArgWordAt58`.
When that heap is set, it saves the thread current heap and switches to the primary heap.
It builds a `TaskConstructArg` from the stack heap slots, `this`, and `CreateArg.parameter` at `+0x60`.
`TaskClassID::create` at `0x02A1B354` constructs the task from `CreateArg.factory`.
When `CreateArg.instance_cb` at `+0x7C` is set, the body calls that callback with the created task.
It then restores the previous thread heap when the primary heap was set.
The body copies `CreateArg.tag` at `+0x78` into `TaskBase+0x64` and `CreateArg.factory` into `TaskBase+0x68`.
When `CreateArg.parent` at `+0x5C` is set, it calls `TreeNode::pushBackChild` at `0x029F2568`.
The function unlocks `mCriticalSection` and returns the created task.
The landed body locks `mCriticalSection`, sets the current heap from the primary stack slot, constructs the task, copies tag and factory, and attaches the task to its parent when that parent is set.

## Landed bodies

Verify is deferred for every body on this list.
`ApplicationFramework.cpp` is in `tools/decomp_build/drop.txt` and does not compile in the harness.
`seadGameFrameworkCafe.cpp` methods are protected, so the harness cannot call them.
`seadMethodTree.cpp` does not link in the harness.
`seadFramework.cpp` `run` does not compile in the harness because the generated wrapper mishandles the `const&` parameters.
`seadDualScreenMethodTreeMgr.cpp` does not link without the `MethodTreeMgr` and `MethodTreeNode` constructors, or without `MethodTreeNode::call`, `pushBackChild_`, and `pushFrontChild_`.
`seadTaskMgr.cpp` does not score in the harness because the generated candidate leaves `TaskMgr` unqualified.
`decomp` stays uncommitted.

| Symbol | Address | File |
| --- | --- | --- |
| `ApplicationFramework::ApplicationFramework` | `0x029C4DB4` | `decomp/src/system/ApplicationFramework.cpp` |
| `ApplicationFramework::setDimEnable` | `0x029C4D34` | `decomp/src/system/ApplicationFramework.cpp` |
| `ApplicationFramework::isDimEnable` | `0x029C4DA8` | `decomp/src/system/ApplicationFramework.cpp` |
| `ApplicationFramework::procDraw_` | `0x029C4FE4` | `decomp/src/system/ApplicationFramework.cpp` |
| `ApplicationFramework::calc_` | `0x029C5104` | `decomp/src/system/ApplicationFramework.cpp` |
| `ApplicationFramework::procCalc_` | `0x029C52CC` | `decomp/src/system/ApplicationFramework.cpp` |
| `ApplicationFramework::swapBuffer_` | `0x029C53F8` | `decomp/src/system/ApplicationFramework.cpp` |
| `ApplicationFramework::waitStartDisplayLoop_` | `0x029C5604` | `decomp/src/system/ApplicationFramework.cpp` |
| `ApplicationFramework::run` | `0x029C4F74` | `decomp/src/system/ApplicationFramework.cpp` |
| `ProcUISaveCallback` | `0x029C4EB8` | `decomp/src/system/ApplicationFramework.cpp` |
| `sead::Framework::procReset_` | `0x029FF1D8` | `decomp/lib/sead/engine/library/modules/src/framework/seadFramework.cpp` |
| `sead::Framework::run` | `0x029FF098` | same sead file |
| `sead::GameFrameworkCafe::GameFrameworkCafe` | `0x02A0224C` | `decomp/lib/sead/engine/library/modules/src/framework/cafe/seadGameFrameworkCafe.cpp` |
| `sead::GameFrameworkCafe::initializeGraphicsSystem` | `0x02A02464` | same sead file |
| `sead::GameFrameworkCafe::getMethodFrameBuffer` | `0x02A02D64` | same sead file |
| `sead::GameFrameworkCafe::runImpl_` | `0x02A02EB4` | same sead file |
| `sead::GameFrameworkCafe::createMethodTreeMgr_` | `0x02A02F0C` | same sead file |
| `sead::GameFrameworkCafe::mainLoop_` | `0x02A02F48` | same sead file |
| `sead::GameFrameworkCafe::gpuMesureEnd_` | `0x02A02F74` | same sead file |
| `sead::GameFrameworkCafe::procFrame_` | `0x02A031A0` | same sead file |
| `sead::GameFrameworkCafe::drawTV_` | `0x02A032C8` | same sead file |
| `sead::GameFrameworkCafe::drawDRC_` | `0x02A03394` | same sead file |
| `sead::GameFrameworkCafe::copyToTV_` | `0x02A03464` | same sead file |
| `sead::GameFrameworkCafe::copyToDRC_` | `0x02A034F8` | same sead file |
| `sead::GameFrameworkCafe::procDraw_` | `0x02A0358C` | same sead file |
| `sead::GameFrameworkCafe::procCalc_` | `0x02A036B8` | same sead file |
| `sead::GameFrameworkCafe::waitForNextFrame_` | `0x02A03748` | same sead file |
| `sead::GameFrameworkCafe::swapBuffer_` | `0x02A03798` | same sead file |
| `sead::GameFrameworkCafe::clearFrameBuffers_` | `0x02A0387C` | same sead file |
| `sead::GameFrameworkCafe::initRun_` | `0x02A03938` | same sead file |
| `sead::MethodTreeNode::pushBackChild_` | `0x029FF490` | `decomp/lib/sead/engine/library/modules/src/framework/seadMethodTree.cpp` |
| `sead::MethodTreeNode::pushFrontChild_` | `0x029FF50C` | same sead file |
| `sead::MethodTreeNode::callRecursive_` | `0x029FF588` | same sead file |
| `sead::MethodTreeNode::call` | `0x029FF618` | same sead file |
| `sead::DualScreenMethodTreeMgr::calc` | `0x029FD93C` | `decomp/src/sead/seadDualScreenMethodTreeMgr.cpp` |
| `sead::DualScreenMethodTreeMgr::drawTop` | `0x029FD944` | same DualScreen file |
| `sead::DualScreenMethodTreeMgr::drawBtm` | `0x029FD94C` | same DualScreen file |
| `sead::DualScreenMethodTreeMgr::DualScreenMethodTreeMgr` | `0x029FC8BC` | same DualScreen file |
| `sead::DualScreenMethodTreeMgr::attachMethod` | `0x029FD520` | same DualScreen file |
| `sead::DualScreenMethodTreeMgr::getRootMethodTreeNode` | `0x029FD620` | same DualScreen file |
| `sead::DualScreenMethodTreeMgr::pauseAll` | `0x029FD6F8` | same DualScreen file |
| `sead::DualScreenMethodTreeMgr::pauseAppCalc` | `0x029FD890` | same DualScreen file |
| `sead::TaskMgr::beforeCalc` | `0x02A01678` | `decomp/lib/sead/engine/library/modules/src/framework/seadTaskMgr.cpp` |
| `sead::TaskMgr::destroyable_` | `0x02A0167C` | same sead file |
| `sead::TaskMgr::afterCalc` | `0x02A0183C` | same sead file |
| `sead::TaskMgr::prepareCreateFromContext_` | `0x02A00DF8` | same sead file |
| `sead::TaskMgr::completeCreateFromContext_` | `0x02A00FCC` | same sead file |

`gpuMesureEnd_` invalidates the GPU counter cache, then converts four counter pairs with `GX2GPUTimeToCPUTime`.
When `mDrawOrder` is TV then DRC, the counter indices are 0, 1, 2, 3.
When the draw order is DRC then TV, the indices are 2, 3, 0, 1.
The release `mGPUMeter` calls are empty inlines.

## Still open

The frame-loop functions tracked on this page now have readable Address bodies.
Verify stays deferred for those bodies.

`docs/developer/framerate.md` used to point at `decomp/docs/frame-loop.md`.
That file is not in the tree.
This page is the frame-loop record.

`runtime/src/hooks/interp.cpp` implements **Frame rate delta time** as a host option.
Retail `mProcCalcRate` stays 1.
The host runs one `procCalc_` per picture and scales the result to 60 Hz time.
