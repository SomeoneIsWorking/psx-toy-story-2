# Toy Story 2 title layer over psxport's native/dynarec runtime.

option(PSXPORT_BUILD_PORT "Build the Toy Story 2 native/dynarec product" ON)

include(${PSXPORT_DIR}/cmake/psxport.cmake)

set(TOYSTORY2_RUNTIME_SOURCES
  game/asset/raw_decompressor.cpp
  game/audio/character_calls.cpp
  game/audio/sound_bank.cpp
  game/boot/guest_main_boot.cpp
  game/boot/graphics_sync.cpp
  game/boot/level_start_presentation.cpp
  game/camera/look_aim.cpp
  game/camera/stick_camera.cpp
  game/camera/visor_reflection.cpp
  game/shooter/aim_pose.cpp
  game/shooter/shoulder_aim.cpp
  game/shooter/world_ray.cpp
  game/cd/file_transfer.cpp
  game/debug/debug_menu.cpp
  game/debug/dev_warp.cpp
  game/execution/guest_execution.cpp
  game/frame/draw_motion.cpp
  game/frame/draw_replay.cpp
  game/frame/draw_section.cpp
  game/frame/field_call.cpp
  game/frame/frame_cut.cpp
  game/frame/frame_boundary.cpp
  game/frame/frame_driver.cpp
  game/frame/outer_loop.cpp
  game/frame/resident_frame.cpp
  game/frame/resident_preparation.cpp
  game/frame/particle_spawns.cpp
  game/frame/segment_motion.cpp
  game/frame/spinner_motion.cpp
  game/frame/world_object_motion.cpp
  game/fmv/movie_player.cpp
  game/front_end/card_screen.cpp
  game/front_end/level_end_screen.cpp
  game/front_end/memory_screen.cpp
  game/front_end/pause_menu.cpp
  game/front_end/title_menu.cpp
  game/input/pad_owner.cpp
  game/input/recording_phase.cpp
  game/options/game_options.cpp
  game/overlay/overlay_images.cpp
  game/overlay/overlay_slot.cpp
  game/render/actor_incarnation.cpp
  game/render/glow_probe.cpp
  game/render/memory_range.cpp
  game/render/mesh_culling.cpp
  game/render/mesh_drawers.cpp
  game/render/mesh_format.cpp
  game/render/host_split.cpp
  game/render/mesh_subdividers.cpp
  game/render/mesh_submitters.cpp
  game/render/near_clip.cpp
  game/render/ordering_tables.cpp
  game/render/panorama_backdrop.cpp
  game/render/world_depth.cpp
  game/render/world_visibility.cpp
  game/render/distant_detail.cpp
  game/front_end/viewfinder_frame.cpp
  game/front_end/still_picture_margins.cpp
  game/render/packet_room.cpp
  game/render/distant_actors.cpp
  game/render/prompt_icons.cpp
  game/render/quad_split.cpp
  game/render/quad_split_attributes.cpp
  game/render/rigid_mesh_drawer.cpp
  game/render/slot_packets.cpp
  game/render/slot_release.cpp
  game/render/slot_tables.cpp
  game/render/hud_sides.cpp
  game/render/slotless_packets.cpp
  game/render/split_engine.cpp
  game/render/static_mesh_drawer.cpp
  game/render/static_mesh_plan.cpp
  game/render/tri_split.cpp
  game/render/tri_split_attributes.cpp
  game/runtime/session.cpp
  game/save/autosave.cpp
  game/save/kept_pickups.cpp
  game/runtime/title_state.cpp
  game/runtime/controls.cpp
  game/runtime/runtime.cpp
  game/widescreen/guest_widescreen.cpp
  game/widescreen/resident_widescreen.cpp
)

function(toystory2_configure_target target)
  target_include_directories(${target} PRIVATE game)
  target_link_libraries(${target} PRIVATE psxport)
  set_target_properties(${target} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
endfunction()

if(PSXPORT_BUILD_PORT)
  psxport_add_product(
    toystory2_port
    CATALOG ts2::createCatalog
    HEADER entry/catalog.h
    SOURCES game/entry/catalog.cpp ${TOYSTORY2_RUNTIME_SOURCES}
  )
  toystory2_configure_target(toystory2_port)
  psxport_add_menu_skin(toystory2_port NAME toystory2 DIR assets/menu)
  psxport_add_first_run_page(toystory2_port DIR assets/first_run)
  if(TARGET gen_gpu_shaders)
    add_dependencies(toystory2_port gen_gpu_shaders)
  endif()
endif()
