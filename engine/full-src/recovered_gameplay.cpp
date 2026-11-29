#include "native-inverse-trigonometry.h"
#include "native-original-empty-ops.h"
#include <cstdio>
#include <cstdlib>
#include "recovered_gameplay.h"
#include "actor_instances.h"
#include "particle_reference_bank.h"

#include <cstring>
#include <algorithm>
#include <new>
#include <utility>

namespace hp1_native::gameplay {
namespace {
constexpr unsigned discard_stack_words(std::uint16_t op)noexcept{return op==0xA8||op==0xAA?4u:op==0x6F||op==0xAF||op==0xB8||op==0xB9?1u:0u;}
// Operand count is a validation property, not an execution category. Other
// two-operand commands have dedicated handlers (including50/51/11B).
constexpr bool scalar_binary_operation(std::uint16_t op)noexcept{
    switch(op){
    case 0x49:case 0x4A:case 0x4B:case 0x4C:case 0x4E:case 0x4F:case 0x53:
    case 0xB5:case 0xB6:case 0xB7:case 0xBA:case 0xBB:case 0xBC:
    case 0xD6:case 0xD7:case 0x14D:return true;
    default:return false;
    }
}
// Immutable EURO1.GAM dispatch words6B7FC/6B0EC. Unsupported ASL commands
// remain refusals; B1 asset self-relocation is deliberately not an integer op.
constexpr OperationEvidence operations[] = {
    {0x147,0,0x521AC,"allocate_counter_effect"},{0x148,0,0x52238,"append_counter_endpoint_pair"},{0x149,0,0x52554,"stop_counter_effect"},
    {0x22,0,0x3E15C,"read_transient_actor_field"},
    {0x37,0,0x3E068,"store_current_root_pose_word"},
    {0x3A,0,0x3DE54,"store_iterator_pose_word"},
    {0x3B,0,0x3DFB4,"store_current_bound_pose_word"},
    {0x39,0,0x3DF00,"store_player_pose_word"}, // r607 item 175
    {0x202,0,0x40AE0,"project_world_text_anchor"},
    {0x1B3,1,0x40750,"draw_centered_inline_scene_text"},
    {0x1E1,0,0x407D0,"draw_centered_stack_scene_text"},
    {0x29,0,0x3E024,"reference_bound_actor_pose_word"},
    {0x1F9,0,0x41E6C,"actor_has_type8_trigger"},
    {0x1F6,0,0x41F20,"signed_integer_remainder"},
    {0x1C0,0,0x40D64,"set_process_projection_scale"},
    {0x1FB,0,0x3B458,"random_other_index_q12"},
    {0xF5,0,0x381C0,"copy_root_full_pose"},
    {0xE9,0,0x38504,"copy_parent_full_pose"},
    {0xF9,0,0x37910,"request_scene_fade"},
    {0x10F,0,0x3F2B8,"swap_map_pieces_at_actor_cell"},
    {0x10E,0,0x3F134,"revert_map_pieces_at_actor_cell"},
    {0x42,0,0x3ECA4,"store_script_relative_word"},
    {0x1B4,0,0x40A18,"set_label_anchor"},
    {0x1F7,0,0x42148,"notify_actor_e0"},
    {0x3C,0,0x3E11C,"store_e0_actor_field"},
    {0x18F,0,0x4ECDC,"release_particle_template_reference"},
    {0x1E3,0,0x3A8F8,"search_waypoint_rectangle_at_root"},
    {0x81,0,0x3BAA0,"set_actor_a0_mode"},
    {0x1A,0,0x3DCC4,"parent_actor_field"},
    {0x13A,1,0x3B050,"set_actor_a0_bit40000000"},
    {0x154,0,0x3FCF4,"current_actor_reference"},
    {0x88,0,0x394A0,"mark_actor_flag40"},
    {0x89,0,0x39480,"clear_actor_flags_40_and_4000000"},
    {0xC5,0,0x394B4,"update_animation_group_world_point"},
    {0xDF,0,0x39A78,"backup_waypoint_link"},
    {0xE0,0,0x39A84,"restore_waypoint_link"},
    {0xAC,0,0x397BC,"source_table_sine"},
    {0xAD,0,0x397F4,"source_table_cosine"},
    {0x1F4,0,0x41C90,"filtered_broadcast_type8_event"},
    {0x1E6,0,0x41AC8,"broadcast_type8_event"},
    {0x1E5,0,0x41A24,"notify_actor_type8_event"},
    {0x1E,0,0x3DDE4,"read_current_camera_direction"},
    {0x161,0,0x3A774,"inside_current_waypoint_rectangle"},
    {0x205,0,0x3A9E4,"clamp_to_waypoint_rectangles"},
    {0x1F5,0,0x3A81C,"search_waypoint_rectangle_xz"},
    {0x1D1,0,0x41348,"clear_owned_animation_primary"},
    {0xBE,0,0x3ADE0,"save_word_560_step"},
    {0x15C,0,0x3FAF8,"squared_distance_xz_q12_four_words"},
    {0x1D8,0,0x41714,"clear_owned_animation_secondary"},
    {0x1D5,0,0x41540,"start_owned_secondary_animation"},
    {0x1D6,0,0x415F0,"seek_owned_secondary_animation"},
    {0x1D7,0,0x416FC,"stop_secondary_animation_clock"},
    {0x1D0,0,0x41334,"stop_primary_animation_clock"},
    {0x166,0,0x3FDD8,"set_base_animation_frame"},
    {0x1D9,0,0x41754,"set_secondary_animation_rate"},
    {0x1D2,0,0x41388,"set_primary_animation_rate"},
    {0x164,0,0x4F86C,"release_actor_particles"},
    {0x11E,0,0x3BC88,"clear_actor_byte_15b"},
    {0x11D,0,0x3BC30,"set_actor_bytes_158_15b"},
    {0x1FC,0,0x42270,"remap_model_texture_faces"},
    {0x1F,0,0x3DE10,"borrow_current_camera_pose_field"},
    {0x38,0,0x3DDA0,"store_current_camera_position"},
    {0x28,0,0x3DFF8,"read_bound_book_actor_position"},
    {0x84,0,0x39924,"original_empty_handler_084"},
    {0xBF,0,0x3AF28,"original_empty_handler_0bf"},
    {0xC8,0,0x3BEE8,"original_empty_handler_0c8"},
    {0xCB,0,0x3BF48,"original_empty_handler_0cb"},
    {0xCD,0,0x3AF54,"original_empty_handler_0cd"},
    {0xCE,0,0x3AF4C,"original_empty_handler_0ce"},
    {0xDA,0,0x37BA8,"original_empty_handler_0da"},
    {0xE4,0,0x3ADD8,"original_empty_handler_0e4"},
    {0xF0,0,0x52E9C,"original_empty_handler_0f0"},
    {0xF3,0,0x52EA4,"original_empty_handler_0f3"},
    {0xFD,0,0x3992C,"original_empty_handler_0fd"},
    {0x100,0,0x37A68,"original_empty_handler_100"},
    {0x101,0,0x52F3C,"original_empty_handler_101"},
    {0x102,0,0x52F34,"original_empty_handler_102"},
    {0x104,0,0x377F4,"original_empty_handler_104"},
    {0x105,0,0x3AF18,"original_empty_handler_105"},
    {0x108,0,0x37AB8,"original_empty_handler_108"},
    {0x110,0,0x3B0C0,"original_empty_handler_110"},
    {0x111,0,0x3BF00,"original_empty_handler_111"},
    {0x112,0,0x37CEC,"original_empty_handler_112"},
    {0x113,0,0x37CFC,"original_empty_handler_113"},
    {0x114,0,0x37CF4,"original_empty_handler_114"},
    {0x11C,0,0x3F43C,"original_empty_handler_11c"},
    {0x11F,0,0x37A78,"original_empty_handler_11f"},
    {0x120,0,0x37A70,"original_empty_handler_120"},
    {0x122,0,0x3AF20,"original_empty_handler_122"},
    {0x129,0,0x3AEC4,"original_empty_handler_129"},
    {0x12D,0,0x3AF5C,"original_empty_handler_12d"},
    {0x130,0,0x37A80,"original_empty_handler_130"},
    {0x131,0,0x37A88,"original_empty_handler_131"},
    {0x132,0,0x39478,"original_empty_handler_132"},
    {0x134,0,0x3AF10,"original_empty_handler_134"},
    {0x139,0,0x3B128,"original_empty_handler_139"},
    {0x13B,0,0x3F44C,"original_empty_handler_13b"},
    {0x13C,0,0x3F454,"original_empty_handler_13c"},
    {0x13F,0,0x3F7DC,"original_empty_handler_13f"},
    {0x140,0,0x3F7E4,"original_empty_handler_140"},
    {0x141,0,0x3F7EC,"original_empty_handler_141"},
    {0x142,0,0x3F7F4,"original_empty_handler_142"},
    {0x145,0,0x3F854,"original_empty_handler_145"},
    {0x14E,0,0x3FC00,"original_empty_handler_14e"},
    {0x156,0,0x3F444,"original_empty_handler_156"},
    {0x178,0,0x3AE8C,"original_empty_handler_178"},
    {0x179,0,0x3AE94,"original_empty_handler_179"},
    {0x17F,0,0x40094,"original_empty_handler_17f"},
    {0x1EB,0,0x41F80,"original_empty_handler_1eb"},
    {0xAF,0,0x3EFC8,"discard_stack_word_af"},
    {0xA8,0,0x38DE0,"discard_four_sound_words_a8"},
    {0xAA,0,0x38DCC,"discard_four_sound_words_aa"},
    {0xB8,0,0x3E9B0,"discard_stack_word_b8"},
    {0xB9,0,0x3E9C4,"discard_stack_word_b9"},
    {0xB0,1,0x3EFDC,"literal_minus_indirect_word"},
    {0x30,0,0x3B6D8,"root_gated_a0_bit4000_or_retry"},
    {0x6F,0,0x37C80,"discard_stack_word"},
    {0x8E,0,0x37BC0,"original_empty_handler_8e"},
    {0x91,0,0x37BB0,"original_empty_handler_91"},
    {0x92,0,0x37BB8,"original_empty_handler_92"},
    {0x3D,0,0x3DCEC,"store_shared_actor_78A24_raw_field"},
    {0x3F,0,0x3EBF8,"store_parent_actor_raw_field"},
    {0x4D,0,0x55D94,"store_indirect_raw_word"},
    {0x1B,0,0x3E91C,"borrow_parent_actor_field"},
    {0x21,0,0x3DF70,"borrow_primary_actor_field"},
    {0x23,0,0x3E184,"borrow_transient_actor_field"},
    {0x26,0,0x3DD30,"read_shared_actor_78A24_field"},
    {0x27,0,0x3DD5C,"borrow_shared_actor_78A24_field"},
    {0x25,0,0x3DEBC,"borrow_iterator_actor_field_word"},
    {0x1C1,0,0x40DA0,"clear_referenced_actor_flags"},
    {0x24,0,0x3DE94,"read_iterator_actor_field"},
    {0x189,0,0x40168,"begin_normal_actor_iterator"},
    {0x18A,0,0x40194,"advance_normal_actor_iterator"},
    {0x1E9,0,0x401E4,"begin_filtered_actor_iterator"}, {0x1EA,0,0x40210,"advance_filtered_actor_iterator"},
    {0x1F8,0,0x42178,"load_story_book"},
    {0x02,1,0x3EAE4,"skip_encoded_records"},
    {0x04,0,0x3E8F4,"load_local"},
    {0x05,0,0x3E9F8,"push_script_word"},
    {0x06,0,0x3E880,"load_global"},
    {0x1C,0,0x3E0AC,"read_bound_root_field"},
    {0x1D,0,0x3E0D8,"reference_bound_root_field"}, // r607 item 182
    {0x1F0,0,0x408BC,"draw_left_aligned_stack_scene_text"}, // r607 item 183
    {0x1F1,0,0x4099C,"draw_right_aligned_stack_scene_text"}, // r607 item 183
    {0x20,0,0x3DF44,"read_player_field"},
    {0x07,0,0x3DC60,"load_actor_field"},
    {0x2A,0,0x398A8,"property_9c_bit20"},
    {0x01,0,0x3B6A8,"property_9c_bit1000000"},
    {0x2E,0,0x3AF6C,"property_9c_bit10000000"}, {0x32,0,0x3813C,"property_9c_bit80000000"},
    {0x33,0,0x380DC,"property_a0_bit100"}, {0x34,0,0x3810C,"property_a0_bit200000"},
    {0x2C,0,0x380D4,"nop_2c"}, {0x2D,0,0x3AF64,"nop_2d"}, {0x35,0,0x398A0,"nop_35"}, {0x36,0,0x39884,"nop_36"},
    {0x1D4,0,0x41460,"write_owned_animation_context_mask"},
    {0xFF,0,0x37858,"store_base_animation_rate140"},
    {0x59,0,0x39834,"store_actor_physical_word14c"},
    {0x55,0,0x3BDE0,"store_actor_scale_halves"},
    {0x56,0,0x3BE08,"store_actor_scale_x"},
    {0x57,0,0x3BE24,"store_actor_scale_y"},
    {0x58,0,0x3BE40,"store_actor_scale_z"},
    {0x16C,0,0x3B52C,"random_signed_remainder"},
    {0x7B,0,0x3A0C0,"turn_yaw_to_waypoint"}, {0x7C,0,0x39EAC,"turn_toward_current_waypoint"},
    {0x5F,0,0x3C074,"move_along_facing_3d"},
    {0x60,0,0x3C0B4,"move_backward_facing_3d"},
    {0x61,0,0x3C24C,"move_sideways_3d"},
    {0x62,0,0x3C28C,"move_sideways_negative_3d"},
    {0x5D,0,0x3C4B4,"move_up_facing_3d"},
    {0x5E,0,0x3C51C,"move_down_facing_3d"},
    {0x15F,0,0x3FB80,"point_in_rectangle_xz"},
    {0x5A,0,0x39850,"store_actor_physical_half150"},
    {0x08,0,0x3E8D4,"reference_actor_local"},
    {0x1C4,0,0x40E44,"subtract_owned_local_word"},
    {0x1C3,0,0x40E0C,"add_owned_local_word"},
    {0x1C5,0,0x40E7C,"multiply_owned_local_word_q12"},
    {0x1C7,0,0x40F34,"shift_left_owned_local_word"},
    {0x1C8,0,0x40F6C,"shift_right_arithmetic_owned_local_word"},
    {0x121,0,0x38DF4,"query_actor_audio_resource"},
    {0xD1,0,0x38924,"start_actor_sound_front_end_result"},
    {0xDE,0,0x38A94,"start_actor_sound_with_volume_result"},
    {0x99,0,0x38ED8,"start_actor_sound"},
    {0x9C,0,0x38F9C,"resume_actor_sound"},
    {0x9D,0,0x391C4,"start_actor_sound_manager1"},
    {0x9E,0,0x39288,"resume_actor_sound_manager1"},
    {0x9A,0,0x39120,"start_actor_sound_manager1_no_result"}, // r607 item 129
    {0x98,0,0x3873C,"stop_actor_sound_channel"},
    {0xA7,0,0x38D08,"start_actor_sound_front_end_pitch"},
    {0xD0,0,0x389EC,"start_actor_sound_front_end"},
    {0xDD,0,0x38B6C,"start_actor_sound_front_end_volume"},
    {0xE1,0,0x386B4,"set_actor_sound_volume"},
    {0x160,0,0x3A608,"advance_waypoint_by_count"},
    {0xF6,0,0x384A4,"load_pose_from_waypoint"},
    {0x1C2,1,0x40DCC,"set_actor_a0_bit10"},
    {0x1A4,0,0x4F444,"emit_particle_at_world_point"},
    {0x1A3,0,0x4F410,"emit_particle_template"},
    {0x1CA,0,0x41014,"signed_inclusive_range_three_words"},
    {0x0A,0,0x3E85C,"global_word_reference"},
    {0x1DB,0,0x40FA4,"global_word_or"},
    {0x0B,0,0x3DC84,"owned_field_reference"},
    {0x0C,2,0x3B8B4,"register_trigger"},
    {0x10,0,0x3EF60,"call_yield"}, {0x11,0,0x3EF34,"call"},
    {0x12,0,0x3F014,"branch_zero_yield"},
    {0x13,0,0x3F0C8,"branch_nonzero_yield"},
    {0x14,0,0x3F058,"branch_zero"}, {0x15,0,0x3F090,"branch_nonzero"},
    {0x17,0,0x3BE5C,"switch_value_table"},
    {0x16,0,0x3EF94,"jump"}, {0x2B,0,0x3EFA8,"jump_yield"},
    {0x2F,0,0x3AF9C,"property_a0_bit10000"},
    {0x31,0,0x38598,"property_a0_bit2"},
    {0x40,0,0x3EC38,"store_actor_field"},
    {0x41,0,0x3EC80,"store_local"}, {0x43,0,0x3ECC8,"store_global"},
    {0x44,0,0x3E7D4,"push_signed16"}, {0x45,1,0x3E7B0,"push32"},
    {0x46,0,0x3C434,"negate_wrapping"},
    {0x48,0,0x3EBA0,"decrement_owned_word_q12"},
    {0x47,0,0x3EB74,"increment_owned_word_q12"},
    {0x49,0,0x55D44,"add_wrapping"}, {0x4A,0,0x55D6C,"subtract_wrapping"},
    {0x4B,0,0x55E04,"multiply_q12"}, {0x4C,0,0x3E1C8,"divide_q12_wrapped_shifts"}, {0x4E,0,0x55DB4,"equal"},
    {0x4F,0,0x3ED88,"signed_less"},
    {0x50,0,0x3B824,"shift_left_q12"},
    {0x51,0,0x3B858,"shift_right_q12"},
    {0x53,0,0x3ECF0,"signed_greater"},
    {0x54,0,0x3EDB8,"bind_model_reference"},
    {0x70,0,0x3B658,"restore_backup_pose"},
    {0x1AB,0,0x40260,"copy_current_camera_pose"},
    {0x71,0,0x3B624,"copy_current_pose_to_backup"},
    {0x63,0,0x3EE84,"sub_actor_yaw_masked24"},
    {0x64,0,0x3EEB0,"add_actor_yaw_masked24"},
    {0x65,0,0x39A20,"sub_actor_roll_masked24"},
    {0x66,0,0x39A4C,"add_actor_roll_masked24"},
    {0x67,0,0x3EEDC,"add_actor_angle24_masked"},
    {0x68,0,0x3EF08,"sub_actor_angle24_masked"},
    {0x6A,0,0x3A3AC,"turn_yaw_toward_root"},
    {0x6C,0,0x39B14,"turn_pitch_toward_point"},
    {0x6D,0,0x39C1C,"turn_yaw_toward_point"},
    {0x75,0,0x3AD88,"loop_previous_waypoint"},
    {0x74,0,0x3A5DC,"loop_next_waypoint"},
    {0x72,0,0x39A90,"copy_link_field"},
    {0x73,0,0x3A5D0,"link_field_to_last_waypoint"},
    {0xE6,0,0x3803C,"clamp_magnitude"},
    {0x159,0,0x3B22C,"squared_distance_q12_point"},
    {0x153,0,0x3FD0C,"turn_yaw_toward_actor"},
    {0x78,0,0x3ABA8,"link_field_to_nearest_waypoint"},
    {0x79,0,0x3AD0C,"link_field_to_farthest_waypoint"},
    {0xC1,0,0x3A50C,"turn_yaw_away_from_root"},
    {0xC9,0,0x37C2C,"save_camera_player_context"},
    {0xCA,0,0x37B34,"restore_camera_player_context"},
    {0x163,0,0x3AC90,"link_field_to_root_nearest_waypoint"},
    {0x103,0,0x3AF30,"increment_saved_raw_word568"},
    {0x1CB,0,0x4107C,"actor_direction_x"},
    {0x1CC,0,0x410DC,"actor_direction_y"},
    {0x1CD,0,0x41114,"actor_direction_z"},
    {0x1DD,0,0x41918,"source_inverse_sine_scan"},
    {0x1DE,0,0x419D4,"source_inverse_sine_quantize"},
    {0x9B,0,0x3937C,"query_actor_sound_position"},
    {0xC4,0,0x3960C,"set_collision_sphere_radius"},
    {0xE5,0,0x385DC,"set_actor_channel_pitch"},
    {0x16F,0,0x3A928,"clamp_to_current_waypoint_segment"},
    {0x1A6,0,0x4F544,"emit_template_particle_with_vector"},
    {0x6E,0,0x39D20,"turn_yaw_and_pitch_toward_point"},
    {0x6B,0,0x3A258,"turn_yaw_and_pitch_toward_root"},
    {0x69,0,0x3A180,"turn_pitch_toward_root"},
    {0xC3,0,0x39740,"rumble_timer_max"},
    {0x97,0,0x385C8,"discard_two"},
    {0xD8,0,0x55EFC,"sign_q12"},
    {0x8B,0,0x3BA2C,"disable_script_and_yield"},
    {0x136,0,0x39688,"remove_collision_sphere"},
    {0x1A5,0,0x4F4D0,"emit_template_particle_from_actor_with_vector"},
    {0x7A,0,0x39FFC,"turn_pitch_toward_current_waypoint"},
    {0x03,1,0x3EA3C,"skip_debug_block"},
    {0xA6,0,0x3BA60,"clear_actor_flags_4a000"},
    {0x7F,0,0x3B0A8,"clear_base_animation"},
    {0x1A9,0,0x4F6D8,"emit_builder_particle_with_vector"},
    {0x1AA,0,0x4F77C,"emit_builder_particle_at_point_with_vector"},
    {0x1CE,0,0x4117C,"start_owned_primary_animation"},
    {0x1EF,1,0x40928,"draw_right_aligned_inline_scene_text"},
    {0x1EE,1,0x40858,"draw_left_aligned_inline_scene_text"},
    {0x207,0,0x3BC90,"set_target_actor_bytes_158_15b"},
    {0x208,0,0x40A60,"scene_string_is_empty"},
    {0x00,0,0x42754,"empty_handler_00"},
    {0x0D,0,0x37C94,"disable_trigger_slot"},
    {0x0E,0,0x37CCC,"suspend_trigger_slot"},
    {0x0F,0,0x37CA8,"resume_trigger_slot"},
    {0x09,0,0x3E9D8,"push_script_relative_reference"},
    {0x18,0,0x3E960,"load_parent_local"},
    {0x19,0,0x3E98C,"reference_parent_local"},
    {0x3E,0,0x3EBCC,"store_parent_local"},
    {0xFE,0,0x374D8,"empty_handler_fe"},
    {0x15D,0,0x3A470,"step_yaw_wrapping"},
    {0x138,0,0x3B0C8,"table_atan2_masked_q12"},
    {0x15A,0,0x3B2B8,"squared_distance_to_xz"},
    {0x12C,0,0x3B1BC,"horizontal_distance_table_sqrt"},
    {0x177,0,0x3AE3C,"raw_table_square_root"},
    {0x1BF,0,0x3F994,"interpolate_wrapped_angle"},
    {0x157,0,0x3F938,"interpolate_wrapping_q12"},
    {0x15B,0,0x3FA7C,"approach_value_by_step"},
    {0x158,0,0x3FA18,"signed_select_three_words"},
    {0x14C,0,0x3BB84,"store_bound_collision_halfword26"},
    {0x82,0,0x398D8,"store_actor_halfword122_and_dirty"},
    {0x86,0,0x42030,"save_primary_to_backup"},
    {0x8A,0,0x3B7F8,"wait_q12"},
    {0x8D,0,0x3E788,"stop"},
    {0xA4,1,0x3BA40,"or_actor_flags_immediate"},
    {0xA5,1,0x3BA78,"clear_actor_flags_immediate"},
    {0xAB,0,0x55E5C,"clear_low_q12"},
    {0xAE,0,0x55E40,"logical_not"},
    {0xB1,1,0x3E810,"push_scene_offset"},
    {0xB2,0,0x3EA20,"return"}, {0xB3,0,0x3E79C,"stop"},
    {0xB5,0,0x55EA4,"logical_and"}, {0xB6,0,0x55E7C,"bit_or"},
    {0xB7,0,0x55ED4,"bit_and"}, {0xBA,0,0x55DDC,"not_equal"},
    {0xBB,0,0x3ED54,"signed_greater_equal"},
    {0xBC,0,0x3ED20,"signed_less_equal"},
    {0xBD,0,0x3B328,"random_range"},
    {0x1B6,0,0x399C4,"query_actor_walls"},
    {0xC0,0,0x39934,"query_actor_floor_c0"},
    {0xB4,0,0x3BF60,"bind_current_root"},
    {0x1BE,0,0x4EDD0,"set_particle_primary_vector_range"},
    {0x1BD,0,0x4ED5C,"set_particle_primary_vector"},
    {0x192,0,0x4EF3C,"set_particle_vector_range_signed16"},
    {0x191,0,0x4EEE4,"set_particle_vector_signed16"},
    {0x199,0,0x4F174,"set_particle_scalar_signed16"},
    {0x198,0,0x4F140,"set_particle_scale_range"},
    {0x197,0,0x4F10C,"set_particle_scale"},
    {0x193,0,0x4EF94,"set_particle_color_offset"},
    {0x194,0,0x4EFEC,"set_particle_color"},
    {0x195,0,0x4F04C,"set_particle_color_range"},
    {0x1A1,0,0x4F348,"set_particle_count_range"},
    {0x18D,0,0x4EBAC,"copy_particle_template"},
    {0x188,0,0x4F384,"set_particle_half3e"},
    {0x1A2,0,0x4F3A8,"set_particle_flags"}, {0x1AC,0,0x4F3DC,"clear_particle_flags"},
    {0x19A,0,0x4F1A8,"set_particle_spread34"}, {0x19B,0,0x4F1D0,"set_particle_spread34_range"},
    {0x1A7,0,0x4F600,"emit_particle_builder"},
    {0x1A8,0,0x4F644,"emit_particle_builder_at_point"},
    {0x17A,0,0x39A9C,"store_waypoint_half08"},
    {0x17B,0,0x39AC4,"store_waypoint_half0a"},
    {0x17C,0,0x39AEC,"store_waypoint_half0c"},
    {0x18C,0,0x4EB8C,"clear_particle_textures"}, {0x1F3,0,0x4EC90,"allocate_particle_template"},
    {0xC7,0,0x3BEF0,"bind_current_player"},
    {0xC6,0,0x3BF08,"bind_current_camera"},
    {0xCF,2,0x3F10C,"debug_header"}, {0xD2,1,0x3E7EC,"push32_alt"},
    {0xD7,0,0x37FAC,"signed_maximum"},
    {0x206,1,0x39090,"read_string_voice_id"},
    {0xD6,0,0x37FF4,"signed_minimum"},
    {0xD3,0,0x38554,"store_actor_halfwords_11c"},
    {0xD4,0,0x3C45C,"absolute_wrapping"},
    {0xD9,5,0x3E314,"spawn_actor"},
    {0x93,5,0x3E2AC,"spawn_actor_at_list_head"},
    {0x1E8,5,0x3E380,"spawn_actor_at_list_tail"},
    {0xE3,0,0x3ADB4,"store_scene_word_e3"},
    {0xE2,0,0x374D0,"debug_noop"}, {0xE8,1,0x52C58,"narration_literal"},
    {0xEC,0,0x3E5A8,"list_insert_after_root"},
    {0x171,0,0x3FFB0,"list_insert_after_anchor_171"},
    {0xED,0,0x3E5D0,"list_move_before_current"},
    {0xF2,1,0x52CA4,"dialogue_literal"},
    {0x109,0,0x3BF24,"assign_dialogue_owner"},
    {0x10A,0,0x3B130,"distance3d_sqrt_to_point"},
    // Original37AC0/37AE0 are the only two handlers in the whole0x69000-byte
    // image that touch RAM789AC. Both are oracle width0 (no operand word), read
    // no script data and need no caller service, so neither has a refusal path:
    // the whole recovered effect is the counter update itself.
    {0x1FA,0,0x309BC,"store_scene_texture_relative_word"},
    {0x170,0,0x3FF88,"list_insert_before_camera_170"},
    {0x1E7,0,0x3FF14,"list_move_to_tail"},
    {0x181,0,0x3FECC,"list_move_to_head"},
    {0x1B5,0,0x305B4,"set_hud_panel"},
    {0x167,0,0x52E0C,"dialogue_q12_prompt"},
    {0x10D,0,0x52EF0,"close_dialogue_window"}, // r607 item 131
    {0x107,1,0x52DB4,"dialogue_literal_prompt"},
    {0x203,0,0x421B4,"story_book_close"},
    {0x1EC,0,0x41F88,"open_save_screen"},
    {0x13D,0,0x3F45C,"find_scene_light_record"},
    {0x13E,0,0x3F5B4,"set_scene_light_intensity"},
    {0x1B2,0,0x405EC,"string_number"},
    {0xFA,0,0x37874,"request_scene_fade_in"},
    {0x172,0,0x375FC,"scene_transition_direct"},
    {0x150,1,0x379C8,"screen_overlay_enable"},
    {0x151,0,0x37A10,"screen_overlay_colour"},
    {0x152,0,0x420D4,"add_actor_light"},
    {0x1B7,0,0x37EF4,"progress_scalar_auto"},
    {0x1B8,0,0x37E2C,"progress_scalar_auto_store"},
    {0x1AE,0,0x40304,"release_word_arena_buffer"},
    {0x137,1,0x3B00C,"set_actor_context_flag400000"},
    {0x117,0,0x3B88C,"bitwise_not"},
    {0x1DC,0,0x40FDC,"and_owned_word"},
    {0x116,0,0x3C380,"move_across_facing_reverse"},
    {0x115,0,0x3C2D0,"move_across_facing"},
    {0xFB,0,0x3C48C,"add_actor_height"},
    {0xFC,0,0x3C4F4,"subtract_actor_height"},
    {0xDB,0,0x3C1A4,"move_along_facing"},
    {0xDC,0,0x3C0F8,"move_against_facing"},
    {0x52,0,0x3B738,"seek_base_animation_frame"},
    {0x7D,0,0x3BF78,"bind_base_animation"},
    {0x7E,0,0x3B094,"stop_base_animation_play_flag"},
    {0xC2,0,0x3977C,"set_process_effect_words"},
    {0x135,0,0x4255C,"increment_process_frame_budget"},
    {0x118,0,0x37AC0,"script_frame_enter"},
    {0x119,0,0x37AE0,"script_frame_leave"},
    {0x11B,0,0x38684,"store_fields_b0_b4"},
    {0x14D,0,0x3F8DC,"angle_difference_q12"},
    {0x15E,1,0x3AFCC,"set_flag_a0_bit80"},
    {0x173,0,0x37D8C,"progress_scalar_read"},
    {0x174,0,0x37DDC,"progress_bit_read"},
    {0x201,0,0x376BC,"request_scene_transition"},
    {0x175,0,0x37D04,"progress_scalar_write"},
    {0x176,0,0x37D4C,"progress_bit_write"},
    {0x18B,0,0x4EB6C,"initialize_startup_block"},
    {0x18E,0,0x4EBE0,"intern_template_reference"},
    {0x1AD,0,0x402B4,"allocate_word_buffer_reference"},
    {0x1ED,0,0x4183C,"transition_base_animation"},
    {0x1C9,0,0x40398,"find_word_buffer_value"},
    {0x1AF,0,0x40338,"read_word_buffer_reference"},
    {0x1B0,0,0x40368,"store_word_buffer_reference"},
    {0x1E2,0,0x40418,"copy_word_buffer_references"},
    {0x190,0,0x4ED28,"append_startup_block"},
    {0x196,0,0x4F0AC,"set_startup_triple"},
    {0x1A0,0,0x4F30C,"set_startup_byte44"},
    {0x19C,0,0x4F21C,"initialize_startup_unsigned_half"},
    {0x19D,0,0x4F258,"update_startup_unsigned_half"},
    {0x19E,0,0x4F294,"initialize_startup_signed_half"},
    {0x19F,0,0x4F2D0,"update_startup_signed_half"},
    {0x1B9,0,0x37F50,"progress_bit_auto"},
    {0x1BA,0,0x37E90,"progress_bit_auto_store"},
    {0x1BB,0,0x3A85C,"root_inside_current_waypoint_rectangle"},
    {0x1BC,0,0x40D48,"move_actor_to_c5_point"},
    {0xCC,0,0x3AE9C,"save_word560_saturating_increment"},
    {0x1DF,0,0x52CF4,"narration_q12"}, {0x1E0,0,0x52D54,"dialogue_q12"},
    {0x1E4,0,0x3EE68,"bind_animation_reference"}
};
std::int32_t signed_bits(std::uint32_t v) noexcept {
    std::int32_t result;
    static_assert(sizeof(result)==sizeof(v));
    std::memcpy(&result,&v,sizeof(result));
    return result;
}
std::int32_t shift_right(std::int32_t v, unsigned bits) noexcept {
    // Explicit arithmetic shift, without relying on C++17 negative >>.
    if (v>=0) return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)>>bits);
    return static_cast<std::int32_t>(-(( -static_cast<std::int64_t>(v)+
        ((std::int64_t{1}<<bits)-1))>>bits));
}
std::int32_t q12_product(std::int32_t a, std::int32_t b) noexcept {
    const auto product=static_cast<std::int64_t>(a)*static_cast<std::int64_t>(b);
    return signed_bits(static_cast<std::uint32_t>(static_cast<std::uint64_t>(product)>>12));
}
std::int32_t absolute_wrapping(std::int32_t v) noexcept {
    return v<0 ? signed_bits(std::uint32_t{0}-static_cast<std::uint32_t>(v)):v;
}
// Original actor-instantiation refusals mapped onto the VM's named statuses.
// Every branch is a refusal with a reason; none of them is a silent no-op.
Status spawn_refusal(hp1native::ActorInstantiationStatus status) noexcept {
    using S=hp1native::ActorInstantiationStatus;
    if (status==S::InvalidEntry || status==S::InvalidResource) return Status::BadReference;
    if (status==S::TruncatedDescriptor) return Status::TruncatedOperand;
    // The recovered spawn service is structurally bound to the supported scene
    // (actor_instances.cpp supported_level) and to the qualified original code
    // words, so an unqualified source or an unsupported scene is a named
    // unsupported service, not a missing one. Only an unreadable source is
    // MissingService.
    if (status==S::UnsupportedSource || status==S::InvalidLevel) return Status::UnsupportedService;
    if (status==S::IoFailure) return Status::MissingService;
    if (status==S::ActorCapacity || status==S::StorageCapacity || status==S::AllocationFailure)
        return Status::ServiceOverflow;
    return Status::InvalidArgument;
}
// Little-endian 32-bit word of a loaded model header. The native level records
// own the original header bytes; no host or guest pointer is formed.
std::uint32_t model_header_u32(const std::uint8_t* header, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(header[offset]) |
           (static_cast<std::uint32_t>(header[offset+1])<<8) |
           (static_cast<std::uint32_t>(header[offset+2])<<16) |
           (static_cast<std::uint32_t>(header[offset+3])<<24);
}
bool branch_target(std::size_t next, std::int32_t delta, std::size_t count,
                   std::size_t& out) noexcept {
    const auto target=static_cast<std::int64_t>(next)+delta;
    if (target<0 || static_cast<std::uint64_t>(target)>=count) return false;
    out=static_cast<std::size_t>(target); return true;
}
bool integer_local(const ActorState& a, std::size_t i) noexcept {
    return i<a.local_count && a.local_kind[i]==ValueKind::Integer;
}
bool progress_id(std::int32_t raw, std::int32_t& id) noexcept {
    id=shift_right(raw,12); return id>=0 &&
        static_cast<std::size_t>(id)<progress_general_bytes*8;
}
// Exact raw script6 words at the semantic seams ported below. XSPD offset and
// the full tuple of original words are compared, not a hash-only identity.
constexpr std::uint32_t npc_0654[] = {
    0x001C0004u, 0x00100014u, 0x00000109u, 0x001C0004u, 0x000001E0u,
};
constexpr std::uint32_t npc_06e4[] = {
    0x00100004u, 0x10000044u, 0x00000176u, 0xFEE60011u, 0x10000044u, 0x001D0041u,
    0x000000B2u, 0x00110004u, 0x00030014u, 0x00160004u, 0x10000044u, 0x00000176u,
    0xFEDD0011u, 0x10000044u, 0x001D0041u, 0x000000B2u,
};
constexpr std::uint32_t npc_0738[] = {
    0x00100004u, 0x00000174u, 0x000A0004u, 0x000000B5u, 0x00140015u, 0x00040004u,
    0x001C0041u, 0xFFBF0011u, 0x00050004u, 0x001C0041u, 0xFFBC0011u, 0x00060004u,
    0x001C0041u, 0xFFB90011u, 0x00070004u, 0x001C0041u, 0xFFB60011u, 0x00080004u,
    0x001C0041u, 0xFFB30011u, 0x00090004u, 0x001C0041u, 0xFFB00011u, 0xFFD30011u,
    0x00170016u, 0x00160004u, 0x00000174u, 0x00110004u, 0x000000B5u, 0x000B0015u,
    0x000A0004u, 0x001C0041u, 0xFFA60011u, 0x000B0004u, 0x001C0041u, 0xFFA30011u,
    0x000C0004u, 0x001C0041u, 0xFFA00011u, 0xFFCA0011u, 0x00070016u, 0x00110004u,
    0x001C0041u, 0xFF9B0011u, 0x00120004u, 0x001C0041u, 0xFF980011u, 0xFEA50011u,
    0x00000044u, 0x00870043u, 0x00000044u, 0x001C0041u, 0x0000007Eu, 0x001F0004u,
    0x00020015u, 0x0000015Eu, 0x00000001u, 0x000000B2u,
};
constexpr std::uint32_t npc_1924[] = {
    0x00030004u, 0x50000044u, 0x0000004Eu, 0x00050014u, 0x10000044u, 0x001E0041u,
    0x10000044u, 0x00030041u, 0x001E0016u, 0x00030004u, 0x60000044u, 0x0000004Eu,
    0x00050014u, 0x24000044u, 0x001E0041u, 0x10000044u, 0x00030041u, 0x00150016u,
    0x00030004u, 0x70000044u, 0x0000004Eu, 0x00050014u, 0x40000044u, 0x001E0041u,
    0x10000044u, 0x00030041u, 0x000C0016u, 0x00030004u, 0x00000045u, 0x00009000u,
    0x0000004Eu, 0x00050014u, 0x09000044u, 0x001E0041u, 0x10000044u, 0x00030041u,
    0x00020016u, 0x05C20044u, 0x001E0041u,
};
constexpr std::uint32_t npc_1b18[] = {
    0x00030004u, 0x40000044u, 0x000000BAu, 0x00570014u, 0x004D001Cu, 0x001E0004u,
    0x0000004Fu, 0x00530014u, 0x00AE0007u, 0x000000AEu, 0x006A0006u, 0x000000B6u,
    0x004E0014u, 0x000E001Cu, 0x004C0014u, 0x00040004u, 0x000A0004u, 0x000000B6u,
    0x00480014u, 0x00040006u, 0x00460015u, 0x00020006u, 0x01000044u, 0x000000B7u,
    0x00420015u, 0x000D0004u, 0x20000044u, 0x000000BAu, 0x003E0014u, 0x000D0004u,
    0x10000044u, 0x000000BAu, 0x10000044u, 0x000000B6u, 0x00380014u, 0x00050007u,
    0x004A001Cu, 0x0000014Du, 0x000000D4u, 0x00000045u, 0x00400000u, 0x0000004Fu,
    0x00300014u, 0x0005001Cu, 0x004A001Cu, 0x0000014Du, 0x000000D4u, 0x00000045u,
    0x00200000u, 0x00000053u, 0x00280014u, 0x00030004u, 0x10000044u, 0x0000004Eu,
    0x00030004u, 0x00000045u, 0x00008000u, 0x0000004Eu, 0x000000B6u, 0x00030004u,
    0x30000044u, 0x0000004Eu, 0x000D0004u, 0x10000044u, 0x000000BAu, 0x000000B5u,
    0x000D0004u, 0x20000044u, 0x000000BAu, 0x000000B5u, 0x000000B6u, 0x00130014u,
    0x001B0004u, 0x00000173u, 0x00360006u, 0x000000B6u, 0x00040014u, 0x00000044u,
    0x00360043u, 0xFAF20011u,
};
constexpr std::uint32_t npc_162c[] = {
    0x00640007u, 0x00590007u, 0x000000B5u, 0x00040014u, 0x007E0007u, 0x00180041u,
    0x007F0007u, 0x00190041u, 0x000D0004u, 0x70000044u, 0x0000004Eu, 0x000D0004u,
    0x00000045u, 0x00008000u, 0x0000004Eu, 0x000000B6u, 0x000D0004u, 0x00000045u,
    0x00009000u, 0x0000004Eu, 0x000000B6u, 0x000D0004u, 0x00000045u, 0x0000A000u,
    0x0000004Eu, 0x000000B6u, 0x00020014u, 0x007F0007u, 0x001A0041u, 0x00110004u,
    0x00040014u, 0x00160004u, 0x00020015u, 0x007F0007u, 0x00160041u, 0x00040004u,
    0x000D0014u, 0x00590007u, 0x00030004u, 0x40000044u, 0x000000BAu, 0x000000B5u,
    0x00020014u, 0x007E0007u, 0x001B0041u, 0x00100004u, 0x00020015u, 0x007F0007u,
    0x00100041u, 0x00020016u, 0x00000044u, 0x00100041u,
};
constexpr std::uint32_t npc_19c0[] = {
    0x00040004u, 0x00080014u, 0x00100004u, 0x00000174u, 0x00050015u, 0x001B0004u,
    0x00030014u, 0x001B0004u, 0x00030004u, 0x00000175u,
};
constexpr std::uint32_t npc_16fc[] = {
    0x00020004u, 0x00020004u, 0x00000174u, 0x000000B5u, 0x00010014u, 0x0000008Du,
    0x00010004u, 0x00040014u, 0x00010004u, 0x00000174u, 0x00010015u, 0xFFFC002Bu,
};
template<std::size_t N>
bool words_match(const ScriptView& s, std::size_t byte,
                 const std::uint32_t (&words)[N]) noexcept {
    const auto start=byte/4;
    if (start>s.count || N>s.count-start) return false;
    for (std::size_t i=0;i<N;++i) if (s.words[start+i]!=words[i]) return false;
    return true;
}
bool qualified_npc(const ScriptView& s) noexcept {
    return s.words && s.count==1933 && s.dpsx_byte_offset==0x6C804 &&
        words_match(s,0x654,npc_0654) &&
        words_match(s,0x6E4,npc_06e4) &&
        words_match(s,0x738,npc_0738) &&
        words_match(s,0x1924,npc_1924) &&
        words_match(s,0x1B18,npc_1b18);
}

} // namespace
const OperationEvidence* operation_evidence(std::uint16_t op) noexcept {
    for (const auto& item:operations) if (item.opcode==op) return &item;
    return nullptr;
}
bool read_position_field(const ActorState& a, std::uint16_t field,
                         std::int32_t& value) noexcept {
    if (field<1 || field>3) return false;
    value=a.position_q12[field-1]; return true;
}
bool write_position_field(ActorState& a, std::uint16_t field,
                          std::int32_t value) noexcept {
    if (field<1 || field>3) return false;
    a.position_q12[field-1]=value; return true;
}
bool read_rotation_field(const ActorState& a,std::uint16_t field,std::int32_t& out) noexcept {
    if(field<4||field>6)return false;
    const auto i=unsigned(field-4);
    for(unsigned b=0;b<3;++b)if(!a.rotation_known[4*i+b])return false;
    out=std::int32_t(a.rotation_words[i]&0x00ffffffu);return true;
}
bool write_rotation_field(ActorState& a,std::uint16_t field,std::int32_t value) noexcept {
    if(field<4||field>6)return false;
    const auto i=unsigned(field-4);a.rotation_words[i]=std::uint32_t(value);
    for(unsigned b=0;b<4;++b)a.rotation_known[4*i+b]=1;
    return true;
}
bool initialize_actor_locals(ActorState& a, std::size_t count,
                             const std::int32_t* p, std::size_t n) noexcept {
    if (count>max_locals || n>count || (n && !p)) return false;
    std::array<std::int32_t,max_locals> copy{};
    for (std::size_t i=0;i<n;++i) copy[i]=p[i];
    a.locals=copy; a.local_count=count;
    a.local_kind.fill(ValueKind::Integer); a.local_script.fill(0);
    return true;
}
bool initialize_npc_talk_radius(const ScriptView& s, ActorState& a) noexcept {
    if (!qualified_npc(s) || a.local_count>max_locals ||
        !integer_local(a,3) || !integer_local(a,30)) return false;
    std::int32_t radius=0x5C2;
    const auto state=a.locals[3];
    if (state==0x5000) radius=0x1000;
    if (state==0x6000) radius=0x2400;
    if (state==0x7000) radius=0x4000;
    if (state==0x9000) radius=0x900;
    a.locals[30]=radius;
    if (state==0x5000 || state==0x6000 || state==0x7000 || state==0x9000)
        a.locals[3]=0x1000;
    return true;
}
NpcProgressDecision evaluate_npc_progress_gate(const ScriptView& s,
                                              const ActorState& a,
                                              const Context& c) noexcept {
    NpcProgressDecision d;
    if (!qualified_npc(s) || !words_match(s,0x16FC,npc_16fc)) return d;
    d.source_byte=0x16FC;
    if (a.local_count>max_locals || !integer_local(a,1) || !integer_local(a,2)) {
        d.gate=NpcProgressGate::InvalidState; return d;
    }
    if (!c.progress || !c.progress->ready) {
        d.gate=NpcProgressGate::MissingProgress; return d;
    }
    std::int32_t stop_id=0; bool stopped=false;
    if (!progress_id(a.locals[2],stop_id) || !progress_bit(*c.progress,stop_id,stopped)) {
        d.gate=NpcProgressGate::InvalidProgressId; return d;
    }
    if (a.locals[2]!=0 && stopped) {
        d.gate=NpcProgressGate::StoppedByBit; d.source_byte=0x1710;
        d.progress_id=stop_id; return d;
    }
    if (a.locals[1]!=0) {
        std::int32_t start_id=0; bool started=false;
        d.source_byte=0x171C;
        if (!progress_id(a.locals[1],start_id) || !progress_bit(*c.progress,start_id,started)) {
            d.gate=NpcProgressGate::InvalidProgressId; return d;
        }
        if (!started) {
            d.gate=NpcProgressGate::WaitingForBit; d.source_byte=0x1728;
            d.progress_id=start_id; return d;
        }
    }
    d.gate=NpcProgressGate::Admitted; d.source_byte=0x172C; return d;
}
bool npc_model_reference(const ScriptView& s, NpcModelReference& out) noexcept {
    constexpr std::uint32_t source[]={0xB1,0x2458,0x54};
    if (!qualified_npc(s) || !words_match(s,0x17BC,source)) return false;
    out={0x2458,0x17BC,0x17C4}; return true;
}
void initialize_fresh_progress(ProgressState& p, ProgressAllocation& slots,
                              std::uint16_t scalar_cursor,
                              std::uint16_t bit_cursor) noexcept {
    p=ProgressState{};
    p.ready=true;
    slots={true,scalar_cursor,scalar_cursor,bit_cursor,bit_cursor};
}
bool allocate_progress_scalar(ProgressState& p, ProgressAllocation& slots,
                              std::int32_t& out) noexcept {
    if (!p.ready || !slots.ready || slots.previous_scalar>=p.scalars.size() ||
        slots.current_scalar>=p.scalars.size()) return false;
    const auto id=slots.previous_scalar;
    static const bool logScalar=std::getenv("HP1_LOG_PROGRESS")!=nullptr; // r607 diagnostic only
    if(logScalar){std::printf("PROGRESS_SCALAR_SLOT id=%u from=%u value=%d\n",unsigned(id),unsigned(slots.current_scalar),int(p.scalars[slots.current_scalar]));std::fflush(stdout);}
    p.scalars[id]=p.scalars[slots.current_scalar];
    ++slots.previous_scalar; ++slots.current_scalar;
    out=id; return true;
}
bool allocate_progress_bit(ProgressState& p, ProgressAllocation& slots,
                           std::int32_t& out) noexcept {
    const auto capacity=p.general_bits.size()*8;
    if (!p.ready || !slots.ready || slots.previous_bit>=capacity ||
        slots.current_bit>=capacity) return false;
    const auto src=slots.current_bit, dst=slots.previous_bit;
    const bool value=(p.general_bits[src/8] & (1u<<(src&7)))!=0;
    auto& byte=p.general_bits[dst/8];
    const auto mask=static_cast<std::uint8_t>(1u<<(dst&7));
    static const bool logBitAllocation=std::getenv("HP1_LOG_PROGRESS")!=nullptr;
    if(logBitAllocation){std::printf("PROGRESS_BIT_SLOT id=%u from=%u before=%d value=%d private_plan=1\n",unsigned(dst),unsigned(src),(byte&mask)?1:0,value?1:0);std::fflush(stdout);}
    byte=static_cast<std::uint8_t>(value ? byte|mask:byte&static_cast<std::uint8_t>(~mask));
    ++slots.previous_bit; ++slots.current_bit;
    out=dst; return true;
}
NpcProgressInitResult initialize_npc_progress_slots(const ScriptView& s,
    ActorState& a, ProgressState& p, ProgressAllocation& slots,
    const NpcProgressInitObservation& observation) noexcept {
    NpcProgressInitResult r;
    if (!qualified_npc(s) || !words_match(s,0x162C,npc_162c)) return r;
    if (!observation.available || a.local_count>max_locals || a.local_count<=27) {
        r.status=NpcProgressInitStatus::InvalidState; return r;
    }
    constexpr std::size_t reads[]={3,4,13,16,17,22};
    for (const auto i:reads) if (!integer_local(a,i)) {
        r.status=NpcProgressInitStatus::InvalidState; return r;
    }
    if (!p.ready || !slots.ready) {
        r.status=NpcProgressInitStatus::MissingProgress; return r;
    }
    auto copy=a; auto progress=p; auto cursor=slots;
    std::size_t scalar_count=0, bit_count=0;
    const auto store=[&](std::size_t local, std::int32_t value) {
        copy.locals[local]=value; copy.local_kind[local]=ValueKind::Integer;
        copy.local_script[local]=0;
    };
    const auto scalar=[&](std::size_t local) {
        std::int32_t id=0;
        if (!allocate_progress_scalar(progress,cursor,id)) return false;
        store(local,id*4096); ++scalar_count; return true;
    };
    const auto bit=[&](std::size_t local) {
        std::int32_t id=0;
        if (!allocate_progress_bit(progress,cursor,id)) return false;
        store(local,id*4096); ++bit_count; return true;
    };
    const auto limit=[&]() {
        r.status=NpcProgressInitStatus::AllocationLimit; return r;
    };
    if (observation.has_waypoints && observation.saved_level_number!=0) {
        if (!scalar(24) || !bit(25)) return limit();
    }
    const auto type=copy.locals[13];
    if (type==0x7000 || type==0x8000 || type==0x9000 || type==0xA000) {
        if (!bit(26)) return limit();
    }
    if (copy.locals[17]!=0 && copy.locals[22]==0 && !bit(22)) return limit();
    if (copy.locals[4]!=0) {
        if (observation.saved_level_number!=0 && copy.locals[3]!=0x4000 &&
            !scalar(27)) return limit();
        if (copy.locals[16]==0 && !bit(16)) return limit();
    } else store(16,0);
    a.locals=copy.locals; a.local_kind=copy.local_kind; a.local_script=copy.local_script;
    p=progress; slots=cursor;
    r.status=NpcProgressInitStatus::Applied;
    r.scalar_allocations=scalar_count; r.bit_allocations=bit_count;
    return r;
}
bool initialize_npc_auto_request(const ScriptView& s, const ActorState& a,
                                 ProgressState& p) noexcept {
    if (!qualified_npc(s) || !words_match(s,0x19C0,npc_19c0) ||
        a.local_count>max_locals || !integer_local(a,4) || !p.ready) return false;
    if (a.locals[4]==0) return true;
    if (!integer_local(a,16)) return false;
    std::int32_t flag_id=0; bool completed=false;
    if (!progress_id(a.locals[16],flag_id) || !progress_bit(p,flag_id,completed)) return false;
    if (completed) return true;
    if (!integer_local(a,27)) return false;
    if (a.locals[27]==0) return true;
    std::int32_t scalar_id=0;
    if (!integer_local(a,3) || !progress_id(a.locals[27],scalar_id) ||
        static_cast<std::size_t>(scalar_id)>=p.scalars.size()) return false;
    const auto low=static_cast<std::uint8_t>(static_cast<std::uint32_t>(shift_right(a.locals[3],12)));
    p.scalars[static_cast<std::size_t>(scalar_id)]=static_cast<std::int8_t>(
        low>=128 ? static_cast<std::int32_t>(low)-256:static_cast<std::int32_t>(low));
    return true;
}
bool progress_bit(const ProgressState& p, std::int32_t id, bool& value) noexcept {
    if (!p.ready || id<0 || static_cast<std::size_t>(id)>=p.general_bits.size()*8) return false;
    const bool episode=id>=200 && id<256;
    const auto index=static_cast<std::uint32_t>(episode ? id-200:id);
    const auto byte=episode ? p.episode_bits[index/8]:p.general_bits[index/8];
    value=(byte & (1u<<(index&7)))!=0; return true;
}
bool set_progress_bit(ProgressState& p, std::int32_t id, bool value) noexcept {
    if (!p.ready || id<0 || static_cast<std::size_t>(id)>=p.general_bits.size()*8) return false;
    const bool episode=id>=200 && id<256;
    const auto index=static_cast<std::uint32_t>(episode ? id-200:id);
    auto& byte=episode ? p.episode_bits[index/8]:p.general_bits[index/8];
    const auto bit=static_cast<std::uint8_t>(1u<<(index&7));
    // r607 diagnostic only (no behaviour change): HP1_LOG_PROGRESS=1 prints every progress bit write.
    static const bool logProgress=std::getenv("HP1_LOG_PROGRESS")!=nullptr;
    if(logProgress&&((byte&bit)!=0)!=value){std::printf("PROGRESS_BIT id=%d value=%d\n",int(id),value?1:0);std::fflush(stdout);}
    byte=static_cast<std::uint8_t>(value ? byte|bit:byte&static_cast<std::uint8_t>(~bit));
    return true;
}
std::int32_t squared_distance_q12(const std::array<std::int32_t,3>& left,
                                  const std::array<std::int32_t,3>& right) noexcept {
    std::uint32_t sum=0;
    for (std::size_t i=0;i<3;++i) {
        const auto delta=signed_bits(static_cast<std::uint32_t>(left[i])-
                                     static_cast<std::uint32_t>(right[i]));
        const auto low=static_cast<std::uint32_t>(shift_right(delta,6))&0xFFFF;
        const auto ir=low>=0x8000 ? static_cast<std::int32_t>(low)-65536:
                                  static_cast<std::int32_t>(low);
        sum+=static_cast<std::uint32_t>(ir*ir); // <=0x40000000 per IR
    }
    return signed_bits(sum);
}
std::int32_t angle_difference_q12(std::int32_t a, std::int32_t b) noexcept {
    auto difference=(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b))&0xFFFFFF;
    if (difference>0x7FF000) difference-=0x1000000;
    return signed_bits(difference);
}
std::int32_t manual_talk_request(std::uint32_t actions, std::int32_t state) noexcept {
    // BC handler3ED20 is LEFT<=RIGHT, not >=. Original right operand is0.
    return (actions&0x8000)!=0 && state<=0 ? 4096:0;
}
NpcDecision evaluate_npc_request(const ScriptView& s, const ActorState& a,
                                 const Globals& g, const Context& c,
                                 const NpcObservation& o) noexcept {
    NpcDecision d;
    auto refuse=[&d](NpcGate gate, std::size_t source) {
        d.gate=gate; d.source_byte=source; return d;
    };
    if (!qualified_npc(s)) return d;
    if (!o.available) return refuse(NpcGate::MissingObservation,0x1B18);
    if (a.local_count>max_locals || c.actor_id<0) return refuse(NpcGate::InvalidState,0x1B18);
    for (const auto i:{3u,4u,10u,13u,27u,30u})
        if (!integer_local(a,i)) return refuse(NpcGate::InvalidState,0x1B18);
    if (a.locals[3]==0x4000) return refuse(NpcGate::State4,0x1B18);
    // Other-actor field77 passes player first, NPC second to4534C.
    d.squared_distance=squared_distance_q12(o.player_position_q12,a.position_q12);
    if (!(d.squared_distance<a.locals[30])) return refuse(NpcGate::TooFar,0x1B28);
    if ((o.dialogue_active || o.dialogue_target_active) && g.values[106]==0)
        return refuse(NpcGate::DialogueBusy,0x1B38);
    if (!(o.player_flags_a0&2)) return refuse(NpcGate::PlayerFlag2Clear,0x1B4C);
    if (!(static_cast<std::uint32_t>(a.locals[4])|static_cast<std::uint32_t>(a.locals[10])))
        return refuse(NpcGate::NoLines,0x1B54);
    if (g.values[4]!=0) return refuse(NpcGate::Global4,0x1B64);
    if (static_cast<std::uint32_t>(g.values[2])&0x100) return refuse(NpcGate::Global2Bit100,0x1B6C);
    if (a.locals[13]==0x2000) return refuse(NpcGate::Type2,0x1B7C);
    // Original1B8C..1BA0 ORs the type!=1 predicate with0x1000. It is
    // unconditionally nonzero; no invented extra condition is substituted.
    if (!(absolute_wrapping(angle_difference_q12(o.npc_yaw_q12,o.bearing_npc_to_player_q12))<0x400000))
        return refuse(NpcGate::NpcFacing,0x1BA4);
    if (!(absolute_wrapping(angle_difference_q12(o.player_yaw_q12,o.bearing_npc_to_player_q12))>0x200000))
        return refuse(NpcGate::PlayerFacing,0x1BC4);
    if (!(a.locals[3]==0x1000 || a.locals[3]==0x8000 ||
          (a.locals[3]==0x3000 && a.locals[13]!=0x1000 && a.locals[13]!=0x2000)))
        return refuse(NpcGate::NpcState,0x1BE4);
    if (!c.progress || !c.progress->ready) return refuse(NpcGate::MissingProgress,0x1C38);
    std::int32_t id=0;
    if (!progress_id(a.locals[27],id) ||
        static_cast<std::size_t>(id)>=c.progress->scalars.size())
        return refuse(NpcGate::InvalidProgressId,0x1C38);
    d.eligible=true;
    d.requested=c.progress->scalars[static_cast<std::size_t>(id)]!=0 || g.values[54]!=0;
    d.gate=d.requested ? NpcGate::Requested:NpcGate::Eligible;
    d.source_byte=d.requested ? 0x1C54:0x1C48;
    d.conversation_entry_byte=d.requested ? 0x820:0;
    return d;
}
NpcDialoguePlan plan_npc_dialogue(const ScriptView& s, const ActorState& a,
                                  const Context& c) noexcept {
    NpcDialoguePlan p;
    if (!qualified_npc(s)) { p.status=Status::UnsupportedOpcode; return p; }
    if (a.local_count>max_locals || c.actor_id<0) return p;
    for (const auto i:{4u,5u,6u,7u,8u,9u,10u,11u,12u,16u,17u,18u,22u})
        if (!integer_local(a,i)) { p.status=Status::BadReference; return p; }
    if (!c.progress || !c.progress->ready) { p.status=Status::BadProgress; return p; }
    std::int32_t first_id=0;
    bool first_flag=false;
    if (!progress_id(a.locals[16],first_id) || !progress_bit(*c.progress,first_id,first_flag)) {
        p.status=Status::BadProgress; return p;
    }
    std::size_t first_local=4, count=6;
    std::int32_t completion=first_id;
    bool completion_valid=true, marks_local29=true;
    if (first_flag && a.locals[10]!=0) {
        std::int32_t second_id=0; bool second_flag=false;
        if (!progress_id(a.locals[22],second_id) || !progress_bit(*c.progress,second_id,second_flag)) {
            p.status=Status::BadProgress; return p;
        }
        if (second_flag && a.locals[17]!=0) {
            first_local=17; count=2; completion_valid=false; marks_local29=false;
        } else {
            first_local=10; count=3;
            completion=second_id; completion_valid=a.locals[17]!=0;
        }
    }
    // Build into a temporary; a bad later string never publishes a partial
    // conversation. Original nonpositive1E0 operands intentionally emit none.
    NpcDialoguePlan ready;
    ready.owner=c.actor_id;
    for (std::size_t i=0;i<count;++i) {
        const auto value=a.locals[first_local+i];
        if (value<=0) continue;
        const auto index=static_cast<std::int64_t>(value/4096)-1;
        if (index<0 || static_cast<std::uint64_t>(index)>=c.dialogue_string_count) {
            p.status=Status::InvalidDialogue; return p;
        }
        ready.events[ready.event_count++]={DialogueChannel::Dialogue,
            static_cast<std::uint32_t>(index),value,0x664/4,0x52D54,c.actor_id};
    }
    ready.completion_bit_valid=completion_valid;
    ready.completion_bit_id=completion_valid ? completion:-1;
    ready.completion_marks_local29=marks_local29;
    ready.status=Status::Planned;
    return ready;
}
Result tick(const ScriptView& script, ActorState& a, Globals& globals,
            const Context& context, std::size_t budget) noexcept {
    Result r;
    r.dialogue_owner=context.dialogue_owner;
    // The caller-owned RAM789AC replacement is readable from the Result on every
    // return path, including the validation refusals below, so a caller that
    // keeps only the Result still sees the exact predicate state.
    r.script_frame_counter=globals.script_frame_counter;
    r.script_owns_frame=globals.script_frame_counter!=0;
    if (!script.words || !script.count || script.count>1024*1024 ||
        a.local_count>max_locals || a.stack_size>max_stack ||
        a.cursor>script.count || !budget || budget>65536) return r;
    a.flags&=~std::uint32_t{2};
    if (a.wait) { --a.wait; r.status=Status::Waiting; return r; }
    if (a.flags&0x10) { r.status=Status::Disabled; return r; }
    auto push=[&a,&r](std::int32_t value, ValueKind kind=ValueKind::Integer, std::uint32_t origin=0) {
        const auto i=a.stack_size++;
        a.stack[i]=value; a.stack_kind[i]=kind; a.stack_script[i]=origin;
        r.stack_written[i]=true;
    };
    // r607 item 190: an animation clip word (+0x138 selector 30 / **(+0x144) selector 140) is a RAW scene address in the original
    // (B1 0x3E810 pushes base + offset, 0x7D / 0x1ED store it as is). Natively a clip on the stack is the scene-relative
    // SceneReference that B1 and the 0x07 30/140 path push, so a clip read from ANOTHER actor (0x1C root, 0x1A parent, 0x24
    // iterator) is projected the same way; 0 stays 0. T1L7M001 script 2 (MirrorHarryFloor: 0x1C 30 -> 0x41/0x04 -> 0x7D) needs it.
    auto push_clip=[&](std::int32_t value)->bool{
        const auto raw=std::uint32_t(value);if(!raw){push(0);return true;}
        if(raw<context.scene_references.base)return false;
        const auto relative=signed_bits(raw-context.scene_references.base);const auto owner=std::uint32_t(context.scene_references.owner);std::uint32_t projected=0;
        if(!context.scene_references.encode(relative,owner,projected)||projected!=raw)return false;
        push(relative,ValueKind::SceneReference,owner);return true;
    };
    auto replace_integer=[&a,&r](std::int32_t value) {
        const auto i=a.stack_size-1;
        a.stack[i]=value; a.stack_kind[i]=ValueKind::Integer; a.stack_script[i]=0;
        r.stack_written[i]=true;
    };
    while (r.executed<budget) {
        r.instruction_word=a.cursor;
        if (a.cursor==script.count) { r.status=Status::ScriptEnd; return r; }
        const auto encoded=script.words[a.cursor];
        const auto op=static_cast<std::uint16_t>(encoded&0xFFFF);
        // Optional read-only observation of the retained ZapPushableBlock
        // callback/loop. It never supplies VM state or changes its scheduling.
        static const bool traceBlockVm=std::getenv("HP1_TRACE_BLOCK_VM")!=nullptr;
        if(traceBlockVm&&script.count==635&&script.words[0]==4u&&a.local_count>26)
            std::printf("BLOCK_VM cursor=%zu op=%u x=%d z=%d speed=%d target=%d moving=%d cooldown=%d reset=%d\n",a.cursor,unsigned(op),a.position_q12[0],a.position_q12[2],a.locals[2],a.locals[4],a.locals[6],a.locals[3],globals.values[162]);
        r.opcode=op;
        const auto* info=operation_evidence(op);
        if (!info) { r.status=Status::UnsupportedOpcode; return r; }
        if(!a.normal_tail_present&&(op==0x54||op==0x1E4)){r.status=Status::UnsupportedActorField;return r;}
        const std::int32_t imm=static_cast<std::int32_t>(encoded>>16)>=0x8000
            ? static_cast<std::int32_t>(encoded>>16)-65536:static_cast<std::int32_t>(encoded>>16);
        const auto after=a.cursor+1;
        if (info->following_words>script.count-after) { r.status=Status::TruncatedOperand; return r; }
        auto next=after+info->following_words;
        if (op==0x109 && context.actor_id<0) { r.status=Status::InvalidArgument; return r; }
        if(op==0x1F8&&!context.story_1f8.load){r.status=Status::MissingService;return r;}
        if((op==0x189||op==0x18A||op==0x1E9||op==0x1EA)&&!context.actor_iterator.apply){r.status=Status::MissingService;return r;}
        std::size_t needed=0;
        if ((op>=0x63&&op<=0x68) || (op>=0x5D&&op<=0x62) || (op==0x7B||op==0x7C) || op==0x1A2 || op==0x1AC || op==0x19A || op==0x19B || op==0x16C || op==0x55 || op==0x56 || op==0x57 || op==0x58 || (op>=0x17A&&op<=0x17C) || op==0x188 || op==0xFF || op==0x1ED || op==0x1AF || op==0x1A1 || op==0x1D5 || op==0x1D6 || op==0x1D9 || op==0x1D2 || op==0x166 || op==0x1D4 || op==0x59 || op==0x5A || op==0x117 || op==0x116 || op==0x115 || op==0xFB || op==0xFC || op==0xDB || op==0xDC || op==0x52 || op==0x7D || op==0x17 || op==0x82 || op==0x199 || op==0x198 || op==0x197 || op==0x18D || op==0xE3 || op==0x1AD || (op>=0x19c&&op<=0x19f) || op==0x1A0 || op==0x1A3 || op==0x190 || op==0x47 || op==0x48 || op==0x41 || op==0x43 || op==0x12 || op==0x14 || op==0x15||op==0x13 ||
            op==0xAC || op==0xAD || op==0x46 || op==0xAE || op==0xB2 || op==0xD4 ||
            op==0x1BA || op==0x37 || op==0x39 || op==0x3A || op==0x3B || op==0x38 || op==0x40 || op==0x8A || op==0xAB || op==0xBD ||
            op==0x54 || op==0x1E4 || op==0xD9 || op==0x93 || op==0x1E8 ||
            op==0x1C0 || op==0x1C1 || op==0x1F8 || op==0x121 || op==0x9B || op==0x99 || op==0x9D || op==0x9A || op==0x98 || op==0xD0 || op==0xD1 || op==0x160 || op==0x173 || op==0x174 || op==0x1DF || op==0x1E0 || op==0x167 || op==0x201) needed=1;
        if (op==0xDE || op==0xDD || op==0x1C9 || op==0xC2 || op==0xE1 || op==0x161 || op==0x1F4 || op==0x1E6 || op==0x1E5 || op==0x15D || op==0xD7 || op==0xD6 || op==0x138 || op==0x12C || op==0x15A || op==0x1C3 || op==0x1C4 || op==0x1C5 || op==0x1C7 || op==0x1C8 || op==0xE6 || op==0x1FA || op==0x1DC || op==0x1DB || op==0x1B0 || op==0x49 || op==0x4A || op==0x4B || op==0x4C || op==0x4E || op==0x4F || op==0x53 ||
            op==0xB5 || op==0xB6 || op==0xB7 || op==0xBA || op==0xBB || op==0xBC ||
            op==0x50 || op==0x51 || op==0x11B ||
            op==0x14D || op==0x175 || op==0x176 || op==0x153 || op==0xC4 || op==0xE5 || op==0x97) needed=2;
        if(op==0x202||op==0x1A8||op==0x1A9)needed=3;
        if(discard_stack_words(op))needed=discard_stack_words(op);
        if(op==0xB0)needed=1;
        if(op==0x1DD||op==0x1DE)needed=1;
        if(op==0x3D||op==0x3F)needed=1;
        if(op==0x4D)needed=2;
        if(op==0x147||op==0x9C||op==0x9E)needed=2;
        if(op==0x148)needed=3;
        if(op==0x149)needed=1;
        if(op==0x1B4||op==0x1B5)needed=2;
        if(op==0x1B8)needed=1;
        if(op==0x1F0||op==0x1F1)needed=1; // r607 item 183 (checked by the stack / Integer gates below)
        if(op==0xFA){needed=1;if(!context.fade_request_fa.request){r.status=Status::MissingService;return r;}}
        if(op==0x172){needed=3;if(!context.scene_transition172.request){r.status=Status::MissingService;return r;}}
        if(op==0x151)needed=4;
        if(op==0x203){needed=1;if(!context.story_1f8.close){r.status=Status::MissingService;return r;}}
        if(op==0x1EC&&!context.save_screen.open){r.status=Status::MissingService;return r;}
        if(op==0x1B2){needed=1;if(!context.world_labels.string_number){r.status=Status::MissingService;return r;}}
        if(op==0x13D){needed=3;if(!context.scene_lights.find){r.status=Status::MissingService;return r;}}
        if(op==0x13E){needed=2;if(!context.scene_lights.set){r.status=Status::MissingService;return r;}}
        if(op==0x152){needed=3;if(!context.actor_lights.add){r.status=Status::MissingService;return r;}}
        if((op==0x1B7||op==0x1B8)&&(!context.progress||!context.progress->ready||!context.progress_slots||!context.progress_slots->ready||!context.actor_refs.progress_slot152)){
            r.status=Status::MissingService;return r;}
        if(op==0x15F)needed=6;
        if(op==0x1F5||op==0x1FC||op==0x1FB||op==0x1F6||op==0x1F9)needed=2;
        if(op==0x6C||op==0x6D||op==0xA7||op==0x10A||op==0x159||op==0x11D||op==0x1CA||op==0x1BF||op==0x157||op==0x15B||op==0x158||op==0x14C||op==0xD3||op==0x1BE||op==0x1BD||op==0x192||op==0x191||op==0x193||op==0x194||op==0x195||op==0x196||op==0x1E2)needed=3;
        if(op==0x205||op==0xC5||op==0x177||op==0x1E1||op==0x18F||op==0xF9||op==0x81||op==0x42||op==0x6A||op==0xC1||op==0x69||op==0xC3||op==0xD8||op==0x1F7||op==0x3C)needed=1;
        if(op==0x1A4||op==0x15C||op==0x6C||op==0x6D||op==0x6E)needed=4;
        if(op==0x1A6)needed=7;
        if(op==0x1A5)needed=4;
        if(op==0x1AA)needed=6;
        if (a.stack_size<needed) { r.status=Status::StackUnderflow; return r; }
        if(op==0x1F6&&(a.stack_kind[a.stack_size-1]!=ValueKind::Integer||a.stack_kind[a.stack_size-2]!=ValueKind::Integer)){
            r.status=Status::BadReference;return r;
        }
        if(op==0x1F9){
            if(!context.trigger_presence1f9.read){r.status=Status::MissingService;return r;}
            if(a.stack_kind[a.stack_size-2]!=ValueKind::ActorReference||a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
        }
        if(op==0x202){
            if(!context.world_labels.project){r.status=Status::MissingService;return r;}
            for(unsigned i=0;i<3;++i)if(a.stack_kind[a.stack_size-1-i]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
        }
        if((op==0x1B3||op==0x1E1)&&!context.world_labels.centered_text){r.status=Status::MissingService;return r;}
        if((op==0x1EF||op==0x1F1)&&!context.world_labels.right_text){r.status=Status::MissingService;return r;}
        if((op==0x1EE||op==0x1F0)&&!context.world_labels.left_text){r.status=Status::MissingService;return r;}
        if(op==0x1AE&&(a.stack_size<1||!context.word_arena.release||a.stack_kind[a.stack_size-1]!=ValueKind::WordArenaBufferReference)){
            r.status=a.stack_size<1?Status::StackUnderflow:!context.word_arena.release?Status::MissingService:Status::BadReference;return r;}
        if(op==0x207){
            if(a.stack_size<4){r.status=Status::StackUnderflow;return r;}
            if(!context.actor_refs.set_bytes158){r.status=Status::MissingService;return r;}
            if(a.stack_kind[a.stack_size-4]!=ValueKind::ActorReference){r.status=Status::BadReference;return r;}
            for(unsigned i=1;i<=3;++i)if(a.stack_kind[a.stack_size-i]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
        }
        if(op==0x208&&(a.stack_size<1||a.stack_kind[a.stack_size-1]!=ValueKind::Integer||(a.stack[a.stack_size-1]>0&&!context.world_labels.string_empty))){
            r.status=a.stack_size<1?Status::StackUnderflow:a.stack_kind[a.stack_size-1]!=ValueKind::Integer?Status::BadReference:Status::MissingService;return r;}
        if(op==0x7F&&!context.base_animation7d.clear){r.status=Status::MissingService;return r;}
        if(op==0x136&&(!context.collision_c4.remove||a.stack_size<1||a.stack_kind[a.stack_size-1]!=ValueKind::Integer)){r.status=!context.collision_c4.remove?Status::MissingService:a.stack_size<1?Status::StackUnderflow:Status::BadReference;return r;}
        if(op==0x03){
            // r607: 0x3EA3C: skip `count` (inline word) instructions; only 0x45 and 0xE2 carry an extra inline word there.
            if(!context.debug_line.advance){r.status=Status::MissingService;return r;}
            auto cursor=std::uint64_t(after)+1;
            for(std::uint32_t i=0;i<script.words[after];++i){
                if(cursor>=script.count){r.status=Status::TruncatedOperand;return r;}
                const auto skipped=script.words[cursor]&0xffffu;cursor+=(skipped==0x45||skipped==0xE2)?2:1;
            }
            if(cursor>script.count){r.status=Status::TruncatedOperand;return r;}
        }
        if((op==0x0D||op==0x0E||op==0x0F)&&(imm<0||!context.trigger_slot_word.update)){r.status=imm<0?Status::InvalidArgument:Status::MissingService;return r;}
        if(op==0x18||op==0x19||op==0x3E){
            if(imm<0){r.status=Status::BadLocal;return r;}
            if((op==0x18&&!context.parent_locals.read)||(op==0x19&&!context.parent_locals.reference)||(op==0x3E&&!context.parent_locals.write)){r.status=Status::MissingService;return r;}
            if(op==0x3E&&(a.stack_size<1||a.stack_kind[a.stack_size-1]!=ValueKind::Integer)){r.status=a.stack_size<1?Status::StackUnderflow:Status::BadReference;return r;}
            if(op!=0x3E&&a.stack_size>=20){r.status=Status::StackOverflow;return r;}
        }
        const auto encodeScene=[&](std::int32_t value,std::uint32_t origin,std::uint32_t& raw){return context.scene_references.encode(value,origin,raw);};
        for(std::size_t i=0;!discard_stack_words(op)&&i<needed;++i){const auto at=a.stack_size-1-i;
            if(a.stack_kind[at]==ValueKind::SceneReference){std::uint32_t raw=0;if(!encodeScene(a.stack[at],a.stack_script[at],raw)){r.status=Status::BadReference;return r;}}
        }
        const bool counterEquality=(op==0x4E||op==0xBA)&&
            (a.stack_kind[a.stack_size-2]==ValueKind::CounterEffectReference||a.stack_kind[a.stack_size-1]==ValueKind::CounterEffectReference);
        bool counterEqualValue=false;
        if(counterEquality){std::uint32_t raw[2]{};for(unsigned i=0;i<2;++i){const auto at=a.stack_size-2+i;
            if(a.stack_kind[at]==ValueKind::CounterEffectReference){if(!encode_counter_reference(a.stack[at],a.stack_script[at],raw[i])){r.status=Status::BadReference;return r;}}
            else if(a.stack_kind[at]==ValueKind::Integer&&!a.stack_script[at])raw[i]=std::uint32_t(a.stack[at]);
            else{r.status=Status::BadReference;return r;}}
            counterEqualValue=raw[0]==raw[1];}
        const bool counterBoolean=(op==0xAE||op==0x12||op==0x13||op==0x14||op==0x15||op==0xB5)&&
            ((needed&&a.stack_kind[a.stack_size-1]==ValueKind::CounterEffectReference)||(needed==2&&a.stack_kind[a.stack_size-2]==ValueKind::CounterEffectReference));
        if(counterBoolean)for(unsigned i=0;i<needed;++i){const auto at=a.stack_size-1-i;std::uint32_t raw=0;
            if(a.stack_kind[at]==ValueKind::CounterEffectReference){if(!encode_counter_reference(a.stack[at],a.stack_script[at],raw)){r.status=Status::BadReference;return r;}}
            else if(a.stack_kind[at]!=ValueKind::Integer||a.stack_script[at]){r.status=Status::BadReference;return r;}}
        if(op==0x147){if(!context.counter_effects.allocate){r.status=Status::MissingService;return r;}}
        if(op==0x148||op==0x149){const auto at=a.stack_size-needed;
            if(a.stack_kind[at]==ValueKind::CounterEffectReference){std::uint32_t raw=0;if(!encode_counter_reference(a.stack[at],a.stack_script[at],raw)){r.status=Status::BadReference;return r;}
                if((op==0x148&&!context.counter_effects.append)||(op==0x149&&!context.counter_effects.stop)){r.status=Status::MissingService;return r;}}
            else if(a.stack_kind[at]!=ValueKind::Integer||a.stack[at]!=0||a.stack_script[at]){r.status=Status::BadReference;return r;}
            if(op==0x148)for(unsigned i=1;i<3;++i)if(a.stack_kind[at+i]!=ValueKind::Integer||a.stack_script[at+i]){r.status=Status::BadReference;return r;}}
        const bool sceneEquality=(op==0x4E||op==0xBA)&&
            (a.stack_kind[a.stack_size-2]==ValueKind::SceneReference||a.stack_kind[a.stack_size-1]==ValueKind::SceneReference);
        if(sceneEquality)for(unsigned i=0;i<2;++i){const auto k=a.stack_kind[a.stack_size-1-i];if(k!=ValueKind::SceneReference&&k!=ValueKind::Integer){r.status=Status::BadReference;return r;}}
        // r607 item 168: 0x4E / 0xBA with a 0x1AD word-buffer reference and an integer (T1L2M001 script 7 word 46: G44 == 4096,
        // while script 1 keeps its 0x1AD buffer base in G44). The buffer is a word-arena block in KSEG0 RAM 0x80000000..0x801FFFFF,
        // so an integer outside that range is never equal, whatever the block address; an integer inside it still refuses.
        const bool bufferEquality=(op==0x4E||op==0xBA)&&a.stack_size>=2&&
            ((a.stack_kind[a.stack_size-2]==ValueKind::WordArenaBufferReference&&a.stack_kind[a.stack_size-1]==ValueKind::Integer)||
             (a.stack_kind[a.stack_size-1]==ValueKind::WordArenaBufferReference&&a.stack_kind[a.stack_size-2]==ValueKind::Integer));
        if(bufferEquality){const auto at=a.stack_kind[a.stack_size-1]==ValueKind::Integer?a.stack_size-1:a.stack_size-2;const auto v=std::uint32_t(a.stack[at]);
            if(v>=0x80000000u&&v<0x80200000u){r.status=Status::BadReference;return r;}}
        const bool actorEquality=(op==0x4E||op==0xBA)&&
            (a.stack_kind[a.stack_size-2]==ValueKind::ActorReference||a.stack_kind[a.stack_size-1]==ValueKind::ActorReference);
        bool actorEqualValue=false;
        if(actorEquality){
            if(!context.actor_refs.equal){r.status=Status::MissingService;return r;}
            const auto n=a.stack_size;std::array<std::int32_t,2> tokens{};std::array<std::uint32_t,2> origins{};
            for(unsigned i=0;i<2;++i){const auto at=n-2+i;
                if(a.stack_kind[at]==ValueKind::ActorReference){tokens[i]=a.stack[at];origins[i]=a.stack_script[at];}
                else if(a.stack_kind[at]==ValueKind::Integer&&a.stack[at]==0&&a.stack_script[at]==0){tokens[i]=0;origins[i]=129;}
                else{r.status=Status::BadReference;return r;}
            }
            if(!context.actor_refs.equal(context.actor_refs.user,tokens[0],origins[0],tokens[1],origins[1],actorEqualValue)){r.status=Status::BadReference;return r;}
        }
        const bool sceneOperand=needed==1&&a.stack_kind[a.stack_size-1]==ValueKind::SceneReference&&
            (op==0x1D5||op==0x1CE||op==0x1ED||op==0xD9||op==0x93||op==0x1E8||op==0x54||op==0x1E4||op==0x7D||op==0x12||op==0x14||op==0x15||op==0x13||op==0x17);
        if(op==0x09){
            // r607: 0x3E9D8 pushes actor cursor (already past this word) + 4*imm: a reference into the current script image.
            const auto at=std::int64_t(script.dpsx_byte_offset)+4ll*std::int64_t(after)+4ll*imm;
            std::uint32_t encoded=0;
            if(!context.scene_references.known){r.status=Status::MissingService;return r;}
            if(at<0||at>0x7fffffff||!encodeScene(std::int32_t(at),std::uint32_t(context.scene_references.owner),encoded)){r.status=Status::BadReference;return r;}
        }
        if(op==0xB1){std::uint32_t encoded=0;
            if(!context.scene_references.known){r.status=Status::MissingService;return r;}
            if(!encodeScene(signed_bits(script.words[after]),std::uint32_t(context.scene_references.owner),encoded)){r.status=Status::BadReference;return r;}
        }

        if((op==0x1C3||op==0x1C4)&&a.stack_kind[a.stack_size-2]==ValueKind::ActorFieldWordReference&&!context.actor_field_words.add_pose){r.status=Status::MissingService;return r;}
        if(op==0x161&&!context.actor_waypoint_link_backup.rectangle){r.status=Status::MissingService;return r;}
        if(op==0x1BB&&(!context.actor_waypoint_link_backup.rectangle||!context.root_field1c.read)){r.status=Status::MissingService;return r;}
        if(op==0xC5){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.point_c5.apply){r.status=Status::MissingService;return r;}
        }
        if((op==0x1F5||op==0x1E3)&&!context.actor_waypoint_link_backup.search_rectangle){r.status=Status::MissingService;return r;}
        if(op==0x1E3&&!context.root_field1c.read){r.status=Status::MissingService;return r;}
        if(op==0x1FC&&!context.texture_remap1fc.remap){r.status=Status::MissingService;return r;}
        if(op==0x11E&&!context.byte_clear11e.clear){r.status=Status::MissingService;return r;}
        if(op==0x11D&&!context.byte_clear11e.set3){r.status=Status::MissingService;return r;}
        if(op==0x1D1&&!context.animation_clear1d1.clear){r.status=Status::MissingService;return r;}
        if(op==0xBE&&!context.lives_be.step){r.status=Status::MissingService;return r;}
        if(op==0x1D8&&!context.animation_clear1d8.clear){r.status=Status::MissingService;return r;}
        if(op==0x164&&!context.particle_release164.release){r.status=Status::MissingService;return r;}
        if(op==0x205){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.actor_waypoint_link_backup.clamp_rectangle){r.status=Status::MissingService;return r;}
        }
        if(op==0x1C0){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.projection1c0.set_scale_q12){r.status=Status::MissingService;return r;}
        }
        if(op==0x1C1){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::ActorReference){r.status=Status::BadReference;return r;}
            if(!context.actor_refs.clear_flags){r.status=Status::MissingService;return r;}
        }
        if(op==0x9B){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.audio_position9b.query){r.status=Status::MissingService;return r;}
        }
        if(op==0x121&&!context.audio_query121.query){r.status=Status::MissingService;return r;}
        if(op==0x201){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.scene_transition201.request){r.status=Status::MissingService;return r;}
        }
        if(op==0x9C||op==0x9E){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer||a.stack_kind[a.stack_size-2]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if((op==0x9C&&!context.sound_resume9c.resume)||(op==0x9E&&!context.sound_resume9e.resume)){r.status=Status::MissingService;return r;}
        }
        if(op==0x99){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.sound_start99.start){r.status=Status::MissingService;return r;}
        }
        if(op==0xD1){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.sound_startde.start){r.status=Status::MissingService;return r;}
        }
        if(op==0xDE){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer||a.stack_kind[a.stack_size-2]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.sound_startde.start){r.status=Status::MissingService;return r;}
        }
        if(op==0xDD){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer||a.stack_kind[a.stack_size-2]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.sound_startd0.start){r.status=Status::MissingService;return r;}
        }
        if(op==0xD0){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.sound_startd0.start){r.status=Status::MissingService;return r;}
        }
        if(op==0x9D||op==0x9A){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.sound_start9d.start){r.status=Status::MissingService;return r;}
        }
        if(op==0xA7&&!context.sound_starta7.start){r.status=Status::MissingService;return r;}
        if(op==0x98&&!context.sound_stop98.stop){r.status=Status::MissingService;return r;}
        if(op==0x1D4&&!context.animation_mask.write){r.status=Status::MissingService;return r;}
        if((op==0xFF||op==0x59||op==0x5A||(op>=0x55&&op<=0x58))&&!context.physical_words.store){r.status=Status::MissingService;return r;}
        if(op==0x52&&!context.base_animation7d.seek_frame52){r.status=Status::MissingService;return r;}
        if(op==0x166&&!context.base_animation7d.seek166){r.status=Status::MissingService;return r;}
        if(op==0x1D5||op==0x1CE){
            const auto at=a.stack_size-1;
            if(a.stack_kind[at]==ValueKind::SceneReference){
                std::uint32_t encoded=0;hp1native::ActorResourceReference checked;
                if(!context.level){r.status=Status::MissingService;return r;}
                if(!encodeScene(a.stack[at],a.stack_script[at],encoded)||!encoded||
                   hp1native::resolve_actor_resource_reference(*context.level,hp1native::ActorResourceReference::Kind::Animation,std::uint32_t(a.stack[at]),checked)!=hp1native::ActorInstantiationStatus::Ok){r.status=Status::BadReference;return r;}
                if(!(op==0x1CE?context.secondary_animation.start_primary:context.secondary_animation.start)){r.status=Status::MissingService;return r;}
            }else if(a.stack_kind[at]!=ValueKind::Integer||a.stack[at]||a.stack_script[at]){r.status=Status::BadReference;return r;}
        }
        if(op==0x1D6&&!context.secondary_animation.seek){r.status=Status::MissingService;return r;}
        if(op==0x1D9&&!context.secondary_animation.rate){r.status=Status::MissingService;return r;}
        if(op==0x1D2&&!context.secondary_animation.rate_primary){r.status=Status::MissingService;return r;}
        if(op==0x1ED){
            const auto at=a.stack_size-1;
            if(a.stack_kind[at]==ValueKind::SceneReference){hp1native::ActorResourceReference checked;
                if(!context.level||hp1native::resolve_actor_resource_reference(*context.level,hp1native::ActorResourceReference::Kind::Animation,std::uint32_t(a.stack[at]),checked)!=hp1native::ActorInstantiationStatus::Ok){r.status=Status::BadReference;return r;}}
            else if(a.stack_kind[at]!=ValueKind::Integer||a.stack[at]||a.stack_script[at]){r.status=Status::BadReference;return r;}
            if(!context.base_animation7d.transition1ed){r.status=Status::MissingService;return r;}
        }
        if(op==0x7D){
            if(a.stack_kind[a.stack_size-1]==ValueKind::SceneReference){hp1native::ActorResourceReference checked;
                if(!context.level||hp1native::resolve_actor_resource_reference(*context.level,hp1native::ActorResourceReference::Kind::Animation,std::uint32_t(a.stack[a.stack_size-1]),checked)!=hp1native::ActorInstantiationStatus::Ok){r.status=Status::BadReference;return r;}}

            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer&&a.stack_kind[a.stack_size-1]!=ValueKind::SceneReference){r.status=Status::BadReference;return r;}
            if(!context.base_animation7d.bind){r.status=Status::MissingService;return r;}
        }
        if(op==0xC3&&!context.process_budget.timer_c3){r.status=Status::MissingService;return r;}
        if(op==0xC2){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer||a.stack_kind[a.stack_size-2]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.process_budget.set_effect_words_c2){r.status=Status::MissingService;return r;}
        }
        if(op==0xE1){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer||a.stack_kind[a.stack_size-2]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.sound_volume_e1.set){r.status=Status::MissingService;return r;}
        }
        if(op==0x08&&(imm<0||std::size_t(imm)>=a.local_count)){r.status=Status::BadLocal;return r;}
        if((op==0x08&&!context.actor_local_refs.reference)||(((op==0x1C3||op==0x1C4)&&a.stack_kind[a.stack_size-2]==ValueKind::ActorLocalReference)&&!context.actor_local_refs.subtract)||(op==0x1C5&&!context.actor_local_refs.multiply_q12)||((op==0x1C7||op==0x1C8)&&!context.actor_local_refs.shift_word)){r.status=Status::MissingService;return r;}
        if((op==0x1C3||op==0x1C4)&&a.stack_kind[a.stack_size-2]==ValueKind::GlobalWordReference&&!context.global_words.add_raw){r.status=Status::MissingService;return r;}
        if((op==0x1C3||op==0x1C4||op==0x1C5||op==0x1C7||op==0x1C8)&&((a.stack_kind[a.stack_size-2]!=ValueKind::ActorLocalReference&&!(op==0x1C5&&a.stack_kind[a.stack_size-2]==ValueKind::GlobalWordReference)&&!((op==0x1C3||op==0x1C4)&&(a.stack_kind[a.stack_size-2]==ValueKind::ActorFieldWordReference||a.stack_kind[a.stack_size-2]==ValueKind::GlobalWordReference||a.stack_kind[a.stack_size-2]==ValueKind::SceneReference||a.stack_kind[a.stack_size-2]==ValueKind::CanonicalSaveWordReference||(a.stack_kind[a.stack_size-2]==ValueKind::WaypointWordReference&&a.stack_script[a.stack_size-2]==0x00770037u)/* item 181 */)))||a.stack_kind[a.stack_size-1]!=ValueKind::Integer)){r.status=Status::BadReference;return r;}
        if(op==0x1C5&&a.stack_kind[a.stack_size-2]==ValueKind::GlobalWordReference&&!context.global_words.multiply_q12){r.status=Status::MissingService;return r;} // r607 item 177
        if((op==0x1C3||op==0x1C4)&&a.stack_kind[a.stack_size-2]==ValueKind::CanonicalSaveWordReference&&(!context.save_words.read||!context.save_words.store)){r.status=Status::MissingService;return r;} // item 167
        // r607 item 144: 0x1C3/0x1C4 (40E0C/40E44: lw (ref); addu/subu a1; sw) on a 0x09 reference: only a word of the EXECUTING script image (M004 script 31).
        if((op==0x1C3||op==0x1C4)&&a.stack_kind[a.stack_size-2]==ValueKind::SceneReference){
            if(!context.scene_references.known||!context.script_word_store42.store||!context.script_word_store42.read){r.status=Status::MissingService;return r;}
            const auto rel=std::int64_t(a.stack[a.stack_size-2])-std::int64_t(script.dpsx_byte_offset);
            if(a.stack_script[a.stack_size-2]!=std::uint32_t(context.scene_references.owner)||rel<0||(rel&3)||std::uint64_t(rel/4)>=script.count){r.status=Status::BadReference;return r;}
        }
        if(op==0x75&&!context.actor_waypoint_link_backup.retreat){r.status=Status::MissingService;return r;}
        if((op==0x74||op==0x160)&&!context.actor_waypoint_link_backup.advance){r.status=Status::MissingService;return r;}
        if(op==0x73&&!context.actor_waypoint_link_backup.to_last){r.status=Status::MissingService;return r;}
        if(op==0x78&&!context.actor_waypoint_link_backup.nearest){r.status=Status::MissingService;return r;}
        if((op==0xC9||op==0xCA)&&!context.actor_context_stack.change){r.status=Status::MissingService;return r;}
        if(op==0x163&&(!context.actor_waypoint_link_backup.nearest_root||(a.waypoint_field_14&&!context.root_field1c.read))){r.status=Status::MissingService;return r;}
        if(op==0x103&&(!context.save_words.read||!context.save_words.store)){r.status=Status::MissingService;return r;}
        if(op==0x79&&!context.actor_waypoint_link_backup.farthest){r.status=Status::MissingService;return r;}
        if(op==0x16F&&!context.actor_waypoint_link_backup.clamp_segment){r.status=Status::MissingService;return r;}
        if(op==0xC4&&!context.collision_c4.store){r.status=Status::MissingService;return r;}
        if(op==0x160&&a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
        if(op==0xF6&&!context.actor_waypoint_link_backup.load_pose){r.status=Status::MissingService;return r;}
        if((op==0xDF||op==0xE0)&&!context.actor_waypoint_link_backup.copy){r.status=Status::MissingService;return r;}
        if(op==0x1DD||op==0x1DE){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if((op==0x1DD||a.stack[a.stack_size-1]<4095)&&!context.source_trigonometry.read){r.status=Status::MissingService;return r;}
        }
        if(op==0x1CB||op==0x1CC||op==0x1CD){
            if(!context.source_trigonometry.read){r.status=Status::MissingService;return r;}
            // RAW32 negation before the table index makes the low pitch bytes significant.
            // The upper byte cannot affect the low24-bit result; roll is not read.
            for(unsigned b=0;b<3;++b)if(a.rotation_known[b]!=1){r.status=Status::UnsupportedActorField;return r;}
            if(op!=0x1CC&&(a.rotation_known[5]!=1||a.rotation_known[6]!=1)){r.status=Status::UnsupportedActorField;return r;}
        }
        if((op==0xAC||op==0xAD)&&!context.source_trigonometry.read){r.status=Status::MissingService;return r;}
        if(op==0x1F4&&!context.actor_broadcast_event.notify_filtered){r.status=Status::MissingService;return r;}
        if(op==0x1E6&&!context.actor_broadcast_event.notify){r.status=Status::MissingService;return r;}
        if(op==0x1E5){
            const bool rawActor=a.stack_kind[a.stack_size-2]==ValueKind::Integer&&a.stack[a.stack_size-2]!=0; // r607 item 147
            if((a.stack_kind[a.stack_size-2]!=ValueKind::ActorReference&&!rawActor)||a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.actor_trigger_event.notify||(rawActor&&!context.actor_trigger_event.notify_raw)){r.status=Status::MissingService;return r;}
        }
        if((op==0x1DB||op==0x1DC)&&((a.stack_kind[a.stack_size-2]!=ValueKind::GlobalWordReference&&a.stack_kind[a.stack_size-2]!=ValueKind::ActorFieldWordReference&&a.stack_kind[a.stack_size-2]!=ValueKind::ActorLocalReference&&!(op==0x1DB&&a.stack_kind[a.stack_size-2]==ValueKind::WaypointWordReference))||a.stack_kind[a.stack_size-1]!=ValueKind::Integer)){r.status=Status::BadReference;return r;}
        if(op==0x1DB&&a.stack_kind[a.stack_size-2]==ValueKind::WaypointWordReference&&!context.actor_waypoint_link_backup.or_word){r.status=Status::MissingService;return r;}
        if((op==0x0A&&!context.global_words.reference)||(op==0x1DB&&a.stack_kind[a.stack_size-2]==ValueKind::GlobalWordReference&&!context.global_words.or_word)||(op==0x1DB&&a.stack_kind[a.stack_size-2]==ValueKind::ActorFieldWordReference&&!context.actor_field_words.or_word)){r.status=Status::MissingService;return r;}
        if(op==0x1DC&&((a.stack_kind[a.stack_size-2]==ValueKind::GlobalWordReference&&!context.global_words.and_word)||(a.stack_kind[a.stack_size-2]==ValueKind::ActorFieldWordReference&&!context.actor_field_words.and_word))){r.status=Status::MissingService;return r;}
        if((op==0x1DB||op==0x1DC)&&a.stack_kind[a.stack_size-2]==ValueKind::ActorLocalReference&&
           !(op==0x1DC?context.actor_local_refs.and_word:context.actor_local_refs.or_word)){r.status=Status::MissingService;return r;}
        const bool word_add=op==0x49&&
            ((a.stack_kind[a.stack_size-2]==ValueKind::WordArenaBufferReference&&a.stack_kind[a.stack_size-1]==ValueKind::Integer)||
             (a.stack_kind[a.stack_size-1]==ValueKind::WordArenaBufferReference&&a.stack_kind[a.stack_size-2]==ValueKind::Integer));
        if(op==0x1B0&&(a.stack_kind[a.stack_size-2]!=ValueKind::WordArenaBufferReference||(a.stack_kind[a.stack_size-1]!=ValueKind::Integer&&a.stack_kind[a.stack_size-1]!=ValueKind::SceneReference&&a.stack_kind[a.stack_size-1]!=ValueKind::ActorReference))){r.status=Status::BadReference;return r;} // r607 item 176: + actor
        if(op==0x1E2&&(a.stack_kind[a.stack_size-3]!=ValueKind::WordArenaBufferReference||a.stack_kind[a.stack_size-2]!=ValueKind::WordArenaBufferReference||a.stack_kind[a.stack_size-1]!=ValueKind::Integer)){r.status=Status::BadReference;return r;}
        if(op==0x1E2&&!context.word_arena.copy){r.status=Status::MissingService;return r;}
        if(word_add&&!context.word_arena.offset){r.status=Status::MissingService;return r;}
        if(op==0x1B0&&(!context.word_arena.store_value&&(!context.word_arena.store||a.stack_kind[a.stack_size-1]!=ValueKind::Integer))){r.status=Status::MissingService;return r;}
        if(op==0x1C9){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::WordArenaBufferReference||(a.stack_kind[a.stack_size-2]!=ValueKind::Integer&&a.stack_kind[a.stack_size-2]!=ValueKind::SceneReference)){r.status=Status::BadReference;return r;}
            if(!context.word_arena.find_value){r.status=Status::MissingService;return r;}
        }
        if(op==0x1AF){if(a.stack_kind[a.stack_size-1]!=ValueKind::WordArenaBufferReference){r.status=Status::BadReference;return r;}if(!context.word_arena.read_value){r.status=Status::MissingService;return r;}}
        if ((op==0x18D||op==0x18F||op==0x1A3) && (a.stack_kind[a.stack_size-1]!=ValueKind::ParticleTemplateReference||a.stack_script[a.stack_size-1]!=hp1native::particle_reference_origin)){r.status=Status::BadReference;return r;}
        if(op==0x1A4){
            const auto base=a.stack_size-4;
            if(a.stack_kind[base]!=ValueKind::ParticleTemplateReference||a.stack_script[base]!=hp1native::particle_reference_origin){r.status=Status::BadReference;return r;}
            for(unsigned i=1;i<4;++i){if(a.stack_kind[base+i]!=ValueKind::Integer){r.status=Status::BadReference;return r;}}
            if(!context.particle_emit1a4.emit){r.status=Status::MissingService;return r;}
        }
        if(op==0x1A5){
            const auto base=a.stack_size-4;
            if(a.stack_kind[base]!=ValueKind::ParticleTemplateReference||a.stack_script[base]!=hp1native::particle_reference_origin){r.status=Status::BadReference;return r;}
            for(unsigned i=1;i<4;++i){if(a.stack_kind[base+i]!=ValueKind::Integer){r.status=Status::BadReference;return r;}}
            if(!context.particle_emit1a4.emit_actor_vector){r.status=Status::MissingService;return r;}
        }
        if(op==0x7A){
            // r607: 0x39FFC = 0x6C toward the CURRENT waypoint (454CC(link+0x10, actor+0x34)); pops only the step.
            if(a.stack_size<1){r.status=Status::StackUnderflow;return r;}
            if(!context.motion3d.pitch||!context.actor_waypoint_link_backup.read){r.status=Status::MissingService;return r;}
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            for(unsigned b=0;b<4;++b)if(a.rotation_known[b]!=1){r.status=Status::UnsupportedActorField;return r;}
        }
        if(op==0x1A6){
            // r607: 0x4F544 pops vz (top), vy, vx as LHU+sign halves, then z, y, x words, then the template (+16 payload).
            const auto base=a.stack_size-7;
            if(a.stack_kind[base]!=ValueKind::ParticleTemplateReference||a.stack_script[base]!=hp1native::particle_reference_origin){r.status=Status::BadReference;return r;}
            for(unsigned i=1;i<7;++i){if(a.stack_kind[base+i]!=ValueKind::Integer){r.status=Status::BadReference;return r;}}
            if(!context.particle_emit1a4.emit_vector){r.status=Status::MissingService;return r;}
        }
        if (op==0x1A3&&!context.particle_emit1a3.emit){r.status=Status::MissingService;return r;}
        // OR with the literal integer zero is the identity on the raw word.
        // Preserve the capability and its provenance; do not expose an address
        // as an integer, normalize it to1, or mint authority. Its consumer
        // performs the usual live-lease validation.
        const bool actorIdentityOr=op==0xB6&&
            ((a.stack_kind[a.stack_size-2]==ValueKind::ActorReference&&a.stack_kind[a.stack_size-1]==ValueKind::Integer&&a.stack[a.stack_size-1]==0)||
             (a.stack_kind[a.stack_size-1]==ValueKind::ActorReference&&a.stack_kind[a.stack_size-2]==ValueKind::Integer&&a.stack[a.stack_size-2]==0));
        // r607 item 134: 0xB6 (55E7C, raw OR) of an Integer and an ActorReference whose ONLY consumer is the next instruction, a
        // conditional branch (0x12..0x15 test the word for zero): the raw OR is nonzero iff the integer is nonzero or the pointer is
        // non-NULL, so 0 / 1 is exact for that consumer (M001 script 12 w1057..1060: '!more | found' loop test). Other consumers refuse.
        bool actorTruthOr=false,actorTruthOrValue=false;
        if(op==0xB6&&!actorIdentityOr&&a.cursor+1<script.count){
            const auto next=script.words[a.cursor+1]&0xFFFFu;
            const auto n=a.stack_size;
            for(unsigned ref=0;ref<2&&!actorTruthOr;++ref){
                const auto at=n-2+ref,other=n-1-ref;
                if(next>=0x12&&next<=0x15&&a.stack_kind[at]==ValueKind::ActorReference&&a.stack_kind[other]==ValueKind::Integer){
                    if(!context.actor_refs.truth){r.status=Status::MissingService;return r;}
                    bool truth=false;
                    if(!context.actor_refs.truth(context.actor_refs.user,a.stack[at],a.stack_script[at],truth)){r.status=Status::BadReference;return r;}
                    actorTruthOr=true;actorTruthOrValue=truth||a.stack[other]!=0;
                }
            }
        }
        const bool actorAnd=op==0xB5&&(a.stack_kind[a.stack_size-2]==ValueKind::ActorReference||a.stack_kind[a.stack_size-1]==ValueKind::ActorReference||
            a.stack_kind[a.stack_size-2]==ValueKind::SceneReference||a.stack_kind[a.stack_size-1]==ValueKind::SceneReference);
        bool andTruth[2]={false,false};
        if(actorAnd){
            for(unsigned operand=0;operand<2;++operand){const auto at=a.stack_size-2+operand;
                if(a.stack_kind[at]==ValueKind::Integer){andTruth[operand]=a.stack[at]!=0;}
                else if(a.stack_kind[at]==ValueKind::SceneReference){
                    // && tests the raw word: an encodable scene reference is a nonzero pointer, token 0 is NULL.
                    std::uint32_t rawScene=0;
                    if(!encodeScene(a.stack[at],a.stack_script[at],rawScene)){r.status=Status::BadReference;return r;}
                    andTruth[operand]=rawScene!=0;
                }
                else if(a.stack_kind[at]==ValueKind::ActorReference){
                    if(!context.actor_refs.truth){r.status=Status::MissingService;return r;}
                    if(!context.actor_refs.truth(context.actor_refs.user,a.stack[at],a.stack_script[at],andTruth[operand])){r.status=Status::BadReference;return r;}
                }else{r.status=Status::BadReference;return r;}
            }
        }
        const bool actorNot=op==0xAE&&a.stack_kind[a.stack_size-1]==ValueKind::ActorReference;
        // r607: 0xAE (55E40 sltiu 1) on a scene reference: 0xB1 (3E810) pushes scene base 0x7B528 + operand, a non-NULL address -> 0
        const bool sceneNot=op==0xAE&&a.stack_kind[a.stack_size-1]==ValueKind::SceneReference;
        bool notTruth=false;
        if(actorNot){
            // 0xAE tests the raw word: an actor pointer is true when it resolves to a live actor (typed NULL = 0).
            if(!context.actor_refs.truth){r.status=Status::MissingService;return r;}
            if(!context.actor_refs.truth(context.actor_refs.user,a.stack[a.stack_size-1],a.stack_script[a.stack_size-1],notTruth)){r.status=Status::BadReference;return r;}
        }
        const bool actorBranch=(op==0x12||op==0x14||op==0x15||op==0x13)&&a.stack_kind[a.stack_size-1]==ValueKind::ActorReference;
        bool actorTruth=false;
        if(actorBranch){
            if(!context.actor_refs.truth){r.status=Status::MissingService;return r;}
            if(!context.actor_refs.truth(context.actor_refs.user,a.stack[a.stack_size-1],a.stack_script[a.stack_size-1],actorTruth)){r.status=Status::BadReference;return r;}
        }
        if(op==0x40&&imm>=34&&imm<=38&&!context.actor_waypoint_link_backup.store_word){r.status=Status::MissingService;return r;}
        if(op>=0x17A&&op<=0x17C&&!context.actor_waypoint_link_backup.store_half){r.status=Status::MissingService;return r;}
        const bool waypointCursorStore=op==0x40&&imm==119;
        if(waypointCursorStore){if(a.stack_kind[a.stack_size-1]!=ValueKind::WaypointReference){r.status=Status::BadReference;return r;}if(!context.actor_waypoint_link_backup.store){r.status=Status::MissingService;return r;}}
        const bool actorCursorStore=op==0x40&&(imm==129||imm==130||imm==131);
        if(actorCursorStore){
            // The original stores the raw word: an ActorReference, or the NULL pointer 0 (e.g. a global holding 0).
            const bool nullInteger=a.stack_kind[a.stack_size-1]==ValueKind::Integer&&a.stack[a.stack_size-1]==0;
            const bool rawLink=(imm==129||imm==130)&&a.stack_kind[a.stack_size-1]==ValueKind::Integer&&a.stack[a.stack_size-1]!=0; // r607 item 159
            if(a.stack_kind[a.stack_size-1]!=ValueKind::ActorReference&&!nullInteger&&!rawLink){r.status=Status::BadReference;return r;}
            if(rawLink&&!context.actor_refs.store_link_raw){r.status=Status::MissingService;return r;}
            if(!(imm==131?context.actor_refs.store_book:imm==130?context.actor_refs.store_parent:context.actor_refs.store_cursor)){r.status=Status::MissingService;return r;}
        }
        // r607 item 135: 0x42 of a particle template / word buffer handle (kind checked again in the 0x42 dispatch).
        // r607 item 158: 0x3A 27 / 28 store the popped actor word raw (iterator+0x160 / +0x15C); the reference is encoded by the service.
        const bool iteratorReferenceStore=op==0x3A&&(imm==27||imm==28)&&a.stack_size>=1&&a.stack_kind[a.stack_size-1]==ValueKind::ActorReference;
        const bool typedWordStore=op==0x42&&a.stack_size>=1&&(a.stack_kind[a.stack_size-1]==ValueKind::ParticleTemplateReference||a.stack_kind[a.stack_size-1]==ValueKind::WordArenaBufferReference||(a.stack_kind[a.stack_size-1]==ValueKind::ActorReference&&a.stack_script[a.stack_size-1]==129u));
        if (!discard_stack_words(op)&&op!=0xB0&&op!=0x3D&&op!=0x3F&&op!=0x4D&&!counterEquality&&!counterBoolean&&op!=0x148&&op!=0x149&&!typedWordStore&&!iteratorReferenceStore&&!sceneEquality&&!actorEquality&&!bufferEquality&&!sceneOperand&&op!=0x1C9&&op!=0x1AF&&op!=0x1E5&&op!=0x153&&op!=0x207&&op!=0x1AE&&op!=0x1F9&&!actorIdentityOr&&!actorTruthOr&&!actorAnd&&!waypointCursorStore&&!actorCursorStore&&!actorBranch&&!actorNot&&!sceneNot&&!word_add&&op!=0x1C1&&op!=0x18D&&op!=0x18F&&op!=0x1F7&&op!=0x1A3&&op!=0x1A4&&op!=0x1A6&&op!=0x1A5&&op!=0x1C3&&op!=0x1C4&&op!=0x1C5&&op!=0x1C7&&op!=0x1C8&&op!=0x1DB&&op!=0x1DC&&op!=0x1E2&&op!=0x1B0&&op!=0x47&&op!=0x48 && op!=0x41 && op!=0xB2 && op!=0x43) {
            for (std::size_t i=0;i<needed;++i) {
                if (a.stack_kind[a.stack_size-1-i]!=ValueKind::Integer) {
                    r.status=Status::BadReference; return r;
                }
            }
        } else if (op==0x41 && a.stack_kind[a.stack_size-1]!=ValueKind::Integer &&
                   a.stack_kind[a.stack_size-1]!=ValueKind::SceneReference &&
                   a.stack_kind[a.stack_size-1]!=ValueKind::ScriptReturn &&
                   a.stack_kind[a.stack_size-1]!=ValueKind::CanonicalSaveWordReference &&
                   a.stack_kind[a.stack_size-1]!=ValueKind::ParticleTemplateReference &&
                   a.stack_kind[a.stack_size-1]!=ValueKind::WordArenaBufferReference &&
                   a.stack_kind[a.stack_size-1]!=ValueKind::GlobalWordReference &&
                   a.stack_kind[a.stack_size-1]!=ValueKind::ActorLocalReference && a.stack_kind[a.stack_size-1]!=ValueKind::ActorReference&&a.stack_kind[a.stack_size-1]!=ValueKind::WaypointReference&&a.stack_kind[a.stack_size-1]!=ValueKind::WaypointWordReference&&a.stack_kind[a.stack_size-1]!=ValueKind::ActorFieldWordReference&&a.stack_kind[a.stack_size-1]!=ValueKind::CounterEffectReference) {
            r.status=Status::BadReference; return r;
        }
        if(op==0x43&&a.stack_kind[a.stack_size-1]!=ValueKind::CounterEffectReference&&a.stack_kind[a.stack_size-1]!=ValueKind::SceneReference&&a.stack_kind[a.stack_size-1]!=ValueKind::WaypointReference&&a.stack_kind[a.stack_size-1]!=ValueKind::WaypointWordReference&&a.stack_kind[a.stack_size-1]!=ValueKind::ActorFieldWordReference&&a.stack_kind[a.stack_size-1]!=ValueKind::ActorReference&&a.stack_kind[a.stack_size-1]!=ValueKind::ActorLocalReference&&a.stack_kind[a.stack_size-1]!=ValueKind::Integer&&a.stack_kind[a.stack_size-1]!=ValueKind::ParticleTemplateReference&&a.stack_kind[a.stack_size-1]!=ValueKind::WordArenaBufferReference&&a.stack_kind[a.stack_size-1]!=ValueKind::GlobalWordReference){r.status=Status::BadReference;return r;}
        if ((op==0x47||op==0x48) && a.stack_kind[a.stack_size-1]!=ValueKind::GlobalWordReference && a.stack_kind[a.stack_size-1]!=ValueKind::ActorLocalReference && a.stack_kind[a.stack_size-1]!=ValueKind::SceneSharedWordReference && a.stack_kind[a.stack_size-1]!=ValueKind::SceneReference && (a.stack_kind[a.stack_size-1]!=ValueKind::CanonicalSaveWordReference||
                         (a.stack[a.stack_size-1]!=0x3e4&&a.stack[a.stack_size-1]!=0x3d8&&(a.stack[a.stack_size-1]<0x3e8||a.stack[a.stack_size-1]>0x3f4||(a.stack[a.stack_size-1]&3)))||a.stack_script[a.stack_size-1]!=0)) {
            r.status=Status::BadReference; return r;
        }
        if (op==0x0B && (imm<115||imm>118) && (imm<1||imm>6) && imm!=37 && imm!=26 && imm!=27 && imm!=28 && imm!=133 && imm!=156 && imm!=137 && imm!=135 && imm!=35 && imm!=61 && imm!=18 && imm!=114 && imm!=113 && (imm<163||imm>166)) {r.status=Status::UnsupportedActorField;return r;} // r607 item 167: + 113
        if((op==0x0B||op==0x07||op==0x40)&&imm>=115&&imm<=118){const auto& w=context.resource_words[unsigned(imm-115)];if((op!=0x40&&!w.read)||(op!=0x07&&!w.store)){r.status=Status::MissingService;return r;}}
        if(op==0x0B&&imm==35&&!context.actor_waypoint_link_backup.word_reference){r.status=Status::MissingService;return r;}
        if(op==0x0B&&imm==37&&(!context.actor_waypoint_link_backup.word_reference||!context.actor_waypoint_link_backup.read||!context.actor_waypoint_link_backup.store_word)){r.status=Status::MissingService;return r;} // r607 item 181
        // Source 0x3C560 selector 137 -> address 0x7C6E4: the same-world scene scalar already owned by scene_shared137.
        if(op==0x0B&&((imm>=1&&imm<=6)||imm==27||imm==28||imm==133||imm==61||imm==18)&&!context.actor_field_words.self_reference){r.status=Status::MissingService;return r;}
        if (op==0x0B && imm==137 && (!context.scene_shared137.read||!context.scene_shared137.store)) {r.status=Status::MissingService;return r;}
        if (op==0x0B && imm==135 && (!context.scene_shared_ba88.read||!context.scene_shared_ba88.store)) {r.status=Status::MissingService;return r;}
        if ((op==0x47||op==0x48) && a.stack_kind[a.stack_size-1]==ValueKind::SceneSharedWordReference){
            const auto shared=a.stack[a.stack_size-1];
            if(!is_scene_shared_address(shared)){r.status=Status::BadReference;return r;}
            const auto& service=*scene_shared_service(context,shared);
            if(!service.read||!service.store){r.status=Status::MissingService;return r;}
        }
        if(op==0x48&&a.stack_kind[a.stack_size-1]==ValueKind::SceneSharedWordReference&&(!is_scene_shared_address(a.stack[a.stack_size-1])||a.stack_script[a.stack_size-1]!=0)){r.status=Status::BadReference;return r;}
        if(op==0x48&&a.stack_kind[a.stack_size-1]==ValueKind::GlobalWordReference&&!context.global_words.subtract_q12){r.status=Status::MissingService;return r;}
        if(op==0x48&&a.stack_kind[a.stack_size-1]==ValueKind::CanonicalSaveWordReference&&!context.save_words.subtract_q12){r.status=Status::MissingService;return r;}
        if(op==0x47&&a.stack_kind[a.stack_size-1]==ValueKind::GlobalWordReference&&!context.global_words.increment_q12){r.status=Status::MissingService;return r;}
        // r607 item 120: 0x47 / 0x48 on a 0x09 reference (cursor + 4*imm): only a word of the EXECUTING script image is admitted.
        if((op==0x47||op==0x48)&&a.stack_kind[a.stack_size-1]==ValueKind::SceneReference){
            if(!context.scene_references.known||!context.script_word_store42.store||!context.script_word_store42.read){r.status=Status::MissingService;return r;}
            const auto rel=std::int64_t(a.stack[a.stack_size-1])-std::int64_t(script.dpsx_byte_offset);
            if(a.stack_script[a.stack_size-1]!=std::uint32_t(context.scene_references.owner)||rel<0||(rel&3)||std::uint64_t(rel/4)>=script.count){r.status=Status::BadReference;return r;}
        }
        if((op==0x47||op==0x48)&&a.stack_kind[a.stack_size-1]==ValueKind::ActorLocalReference&&!context.actor_local_refs.subtract){r.status=Status::MissingService;return r;}
        if(op==0x0B&&imm==113&&(!context.save_words.read||!context.save_words.store)){r.status=Status::MissingService;return r;} // item 167
        if (((op==0x0B&&(imm==156||imm==114||(imm>=163&&imm<=166)))||(op==0x47&&a.stack_kind[a.stack_size-1]==ValueKind::CanonicalSaveWordReference))&&!context.save_words.add_q12) {r.status=Status::MissingService;return r;}
        std::int32_t facingX=0,facingZ=0;
        if(op==0xDB||op==0xDC||op==0x115||op==0x116){
            //3C0F8/3C1A4 use only yaw bits12..23; the lower and upper
            //bytes do not participate in either table index.
            if(a.rotation_known[5]!=1||a.rotation_known[6]!=1){r.status=Status::BadReference;return r;}
            if(!context.source_trigonometry.read){r.status=Status::MissingService;return r;}
            const auto yaw=signed_bits(a.rotation_words[1]);
            const bool lateral=op==0x115||op==0x116;
            const auto second=lateral?signed_bits(a.rotation_words[1]+0x800000u):yaw;
            if(!context.source_trigonometry.read(context.source_trigonometry.user,yaw,lateral,facingX)||
               !context.source_trigonometry.read(context.source_trigonometry.user,second,!lateral,facingZ)){
                r.status=Status::BadReference;return r;
            }
        }
        const bool call=op==0x10 || op==0x11;
        const bool pushes=call || op==0x1CB || op==0x1CC || op==0x1CD || op==0xB0 || op==0x04 || op==0x05 || op==0x06 || op==0x44 ||
            op==0x1B || op==0x21 || op==0x23 || op==0x26 || op==0x27 || op==0x08 || op==0x0A || op==0x45 || op==0x18E || op==0x1C || op==0x20 || op==0x22 || op==0x24 || op==0x25 || op==0x29 || op==0x07 || op==0x0B || op==0xB1 || op==0xD2 || op==0x1B9 || op==0x1B7 || op==0x206 || op==0x154 || op==0x1A || op==0x1E3;
        if (pushes && a.stack_size==max_stack) { r.status=Status::StackOverflow; return r; }
        if ((op==0x04 || op==0x41) && (imm<0 || static_cast<std::size_t>(imm)>=a.local_count)) {
            r.status=Status::BadLocal; return r;
        }
        if (op==0x04 && a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::Integer &&
                       a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::SceneReference &&
                       a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::ScriptReturn &&
                       a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::CanonicalSaveWordReference &&
                       a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::ParticleTemplateReference &&
                       a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::WordArenaBufferReference &&
                       a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::GlobalWordReference &&
                       a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::ActorLocalReference && a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::ActorReference&&a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::WaypointReference&&a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::WaypointWordReference&&a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::ActorFieldWordReference&&a.local_kind[static_cast<std::size_t>(imm)]!=ValueKind::CounterEffectReference) {
            r.status=Status::BadReference; return r;
        }
        if ((op==0x0A || op==0x06 || op==0x43) && (imm<0 || static_cast<std::size_t>(imm)>=global_count)) {
            r.status=Status::BadGlobal; return r;
        }
        if(op==0x04&&a.local_kind[std::size_t(imm)]==ValueKind::SceneReference){std::uint32_t raw=0;if(!encodeScene(a.locals[std::size_t(imm)],a.local_script[std::size_t(imm)],raw)){r.status=Status::BadReference;return r;}}
        if(op==0x06&&globals.value_kind[std::size_t(imm)]==ValueKind::SceneReference){std::uint32_t raw=0;if(!encodeScene(globals.values[std::size_t(imm)],globals.value_origin[std::size_t(imm)],raw)){r.status=Status::BadReference;return r;}}
        const bool branch=op==0x12 || op==0x14 || op==0x15||op==0x13 || op==0x16 || op==0x2B;
        bool take=op==0x16 || op==0x2B || call;
        if (op==0x12 || op==0x14) take=sceneOperand?false:actorBranch?!actorTruth:a.stack[a.stack_size-1]==0;
        if (op==0x15||op==0x13) take=sceneOperand|| (actorBranch?actorTruth:a.stack[a.stack_size-1]!=0);
        if ((branch || call) && take && !branch_target(after,imm,script.count,next)) {
            r.status=Status::InvalidTarget; return r;
        }
        if(op==0x17){
            const auto countAt=std::int64_t(after)+imm+1;
            if(countAt<0||std::uint64_t(countAt)>=script.count){r.status=Status::InvalidTarget;return r;}
            const auto count=script.words[std::size_t(countAt)];auto cursor=std::size_t(countAt)+1;
            for(std::uint32_t entry=0;entry<count;++entry){
                if(cursor>=script.count){r.status=Status::TruncatedOperand;return r;}
                const auto encodedKey=script.words[cursor++];std::int32_t key=0;
                if((encodedKey&65535u)==0x44){const auto high=encodedKey>>16;key=high<=32767?std::int32_t(high):std::int32_t(high)-65536;}
                else {if(cursor>=script.count){r.status=Status::TruncatedOperand;return r;}key=signed_bits(script.words[cursor++]);}
                if(cursor>=script.count){r.status=Status::TruncatedOperand;return r;}
                const auto destination=signed_bits(script.words[cursor++]);
                if(a.stack[a.stack_size-1]==key){
                    if(!branch_target(after,destination,script.count,next)){r.status=Status::InvalidTarget;return r;}
                    break;
                }
            }
        }
        // Operation-specific validation for the extended subset. Every refusal
        // below leaves the opcode and its operands unconsumed and mutates
        // nothing, exactly like the pre-existing refusals above.
        std::size_t trigger_target=0, trigger_continuation=0, data_word=0;
        ValueKind data_kind=ValueKind::Integer;std::uint32_t data_origin=0;std::uint32_t data_value=0;bool data_value_known=false; // r607 item 135
        std::uint32_t trigger_slot=0;
        // Operation54 must read the loaded model header before it commits
        // anything, so the whole reference is qualified here and only applied in
        // the dispatch below. bound_flag_a0_20 is the exact3EDD8 condition.
        bool bound_flag_a0_20=false;bool bound_flag_9c_80=false; // r607 item 219
        if (op==0x05) {
            // Original3E9F8 reads the word at (pc after the opcode)+imm*4, i.e.
            // script word (cursor+1)+imm, and pushes it. That word is script data,
            // not an instruction, so it is bounds-checked here.
            const auto index=static_cast<std::int64_t>(after)+imm;
            if (index<0 || static_cast<std::uint64_t>(index)>=script.count) {
                r.status=Status::InvalidTarget; return r;
            }
            data_word=static_cast<std::size_t>(index);
            // r607 item 135: a word a 0x42 typed store wrote pushes back with that handle kind (0x3E9F8 copies the raw pointer).
            if(context.script_word_store42.kind&&!context.script_word_store42.kind(context.script_word_store42.user,std::uint32_t(index),data_kind,data_origin,data_value)){r.status=Status::BadReference;return r;}
            data_value_known=context.script_word_store42.kind!=nullptr;
        }
        if(op==0x1E){if((imm<150||imm>152)&&(imm<1||imm>6)&&(imm<75||imm>78)&&imm!=158&&imm!=74&&imm!=110){r.status=Status::UnsupportedActorField;return r;}if(!context.direction_fields.camera_read){r.status=Status::MissingService;return r;}}
        if(op==0x1F){if(imm<1||imm>6){r.status=Status::UnsupportedActorField;return r;}if(!context.actor_field_words.camera_reference){r.status=Status::MissingService;return r;}}
        if(op==0x1D){if(imm<1||imm>6){r.status=Status::UnsupportedActorField;return r;}if(!context.actor_field_words.root_reference){r.status=Status::MissingService;return r;}if(a.stack_size>=20){r.status=Status::StackOverflow;return r;}} // r607 item 182
        if(op==0xB0&&!context.raw_word_store.literal_minus_word){r.status=Status::MissingService;return r;}
        if(op==0x30&&!context.actor_refs.root_present){r.status=Status::MissingService;return r;}
        if(op==0x3D||op==0x3F){
            if((imm<1||imm>12)&&imm!=18&&imm!=26&&imm!=27&&imm!=28&&imm!=47&&imm!=52&&imm!=61&&imm!=133){r.status=Status::UnsupportedActorField;return r;}
            if(!context.raw_word_store.selected){r.status=Status::MissingService;return r;}
        }
        if(op==0x4D&&!context.raw_word_store.indirect){r.status=Status::MissingService;return r;}
        if(op==0x1B||op==0x21||op==0x23||op==0x27){
            if((imm<1||imm>6)&&imm!=18&&imm!=26&&imm!=27&&imm!=28&&imm!=61&&imm!=133){r.status=Status::UnsupportedActorField;return r;}
            if((op==0x1B&&!context.actor_field_words.parent_reference)||(op==0x23&&!context.actor_field_words.transient_reference)||((op==0x21||op==0x27)&&!context.actor_field_words.selected_reference)){r.status=Status::MissingService;return r;}
        }
        if(op==0x26){
            if(imm<0||(imm>9&&imm!=14&&imm!=29&&imm!=77&&imm!=78&&imm!=75&&imm!=76&&imm!=81&&imm!=82&&imm!=83&&imm!=158&&imm!=138&&imm!=31&&imm!=47&&imm!=140&&!(imm>=10&&imm<=13)&&imm!=15&&imm!=16&&imm!=18&&!(imm>=19&&imm<=22)&&imm!=26&&imm!=28&&imm!=30)){r.status=Status::UnsupportedActorField;return r;}
            if(!context.shared_field26.read){r.status=Status::MissingService;return r;}
        }
        if(op==0x25){
            if(imm!=28&&imm!=26/* r607 item 187 */){r.status=Status::UnsupportedActorField;return r;}
            if(!context.actor_field_words.reference){r.status=Status::MissingService;return r;}
        }
        if(op==0x39){ // r607 item 175: 3DF00, 3C560 selectors 1..6 on the player actor [0x78A30]
            if(imm<1||imm>6){r.status=Status::UnsupportedActorField;return r;}
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.actor_refs.player_store_position){r.status=Status::MissingService;return r;}
        }
        if(op==0x37||op==0x3B){
            if((imm<1||imm>6)&&!(op==0x37&&imm==47)&&imm!=26/* r607 item 186 */){r.status=Status::UnsupportedActorField;return r;} // 0x37/47: word 0 of the root's own collision block (0x3C664: *(root+0xE4))
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!(op==0x37?context.actor_refs.root_store_position:context.actor_refs.bound_store_position)){r.status=Status::MissingService;return r;}
        }
        if(op==0x3A){
            // r607 item 158: 3C560 table 0x76490 [26]/[27] = 0x3C618/0x3C620 -> iterator+0x160 / +0x15C, raw sw at 3DE80.
            if((imm<1||imm>6)&&imm!=27&&imm!=28){r.status=Status::UnsupportedActorField;return r;}
            if(a.stack_kind[a.stack_size-1]==ValueKind::ActorReference&&(imm==27||imm==28)){if(!context.actor_refs.iterator_store_reference){r.status=Status::MissingService;return r;}}
            else if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.actor_refs.iterator_store_position){r.status=Status::MissingService;return r;}
        }
        if(op==0x38){if(imm<1||imm>6){r.status=Status::UnsupportedActorField;return r;}if(!context.actor_refs.camera_store_position){r.status=Status::MissingService;return r;}}
        // r607 item 130: 0x28 163..166: 0x3DFF8 passes [0x78A2C] to 3C8F0 but the 163..166 bodies (0x3DA70..0x3DAAC) never read it
        // -> the same save words +0x3E8..+0x3F4 as 0x07 (Hub1Item pickup counters, reached through 0x0C trigger handlers).
        if(op==0x28&&imm>=163&&imm<=166){if(!context.save_words.read){r.status=Status::MissingService;return r;}}
        else if(op==0x28){if((imm<1||imm>6)&&imm!=26&&imm!=52&&(imm<75||imm>78)){r.status=Status::UnsupportedActorField;return r;}if(!context.actor_refs.book_field){r.status=Status::MissingService;return r;}}
        if(op==0x29){if(imm<1||imm>6){r.status=Status::UnsupportedActorField;return r;}if(!context.book_field29.reference){r.status=Status::MissingService;return r;}}
        if(op==0x24||op==0x1A){
            if(((imm<1||imm>22||imm==17)&&imm!=25&&imm!=26&&imm!=27&&imm!=28&&imm!=29/* r607 item 188 */&&imm!=30&&imm!=74&&imm!=158&&imm!=75&&imm!=76&&imm!=77&&imm!=78&&imm!=47&&imm!=52&&imm!=56&&imm!=58&&(imm<81||imm>83)&&!(op==0x24&&imm==110))){r.status=Status::UnsupportedActorField;return r;}
            if(op==0x24&&imm==110&&!context.cell_zone.read){r.status=Status::MissingService;return r;}
            if(!(op==0x1A?context.parent_field1a.read:context.iterator_field24.read)){r.status=Status::MissingService;return r;}
            if(imm==74&&!context.angle138.read){r.status=Status::MissingService;return r;}
            if(imm==158&&!context.motion3d.pitch){r.status=Status::MissingService;return r;}
        }
        if(op==0x20||op==0x1C){
            if(imm<0||(imm>9&&imm!=14&&!(op==0x20&&(imm==74||imm==75||imm==158||(imm>=147&&imm<=149)))&&!(op==0x1C&&(imm==81||imm==82||imm==83||imm==110||imm==158||imm==138||imm==74||imm==75||imm==76||imm==77||imm==78||imm==10||imm==11||imm==12||imm==13||imm==15||imm==16||imm==18||(imm>=19&&imm<=22)||imm==26||imm==28||imm==29||imm==30||imm==31||imm==47||imm==140/* r607 item 178 */)))){r.status=Status::UnsupportedActorField;return r;}
            if(!(op==0x20?context.player_field20.read:context.root_field1c.read)){r.status=Status::MissingService;return r;}
            if(op==0x1C&&imm==74&&!context.angle138.read){r.status=Status::MissingService;return r;}
        }
        if(op==0x22){
            if(imm!=28&&imm!=26&&imm!=133&&imm!=27&&imm!=74&&(imm<147||imm>149)&&(imm<1||imm>9)){r.status=Status::UnsupportedActorField;return r;}
            if(!context.actor_refs.e0_field||(imm==74&&!context.angle138.read)){r.status=Status::MissingService;return r;}
        }
        if (op==0x07 && (imm<115||imm>118) && imm!=26 && imm!=153 && imm!=173 && imm!=146 && imm!=145 && imm!=140 && imm!=18 && imm!=63 && imm!=64 && imm!=65 && imm!=66 && imm!=67 && imm!=68 && imm!=69 && imm!=70 && imm!=71 && imm!=72 && imm!=73 && imm!=169 && imm!=87 && imm!=176 && imm!=177 && (imm<163||imm>166) && (imm<122||imm>124) && imm!=136 && imm!=99 && imm!=78 && imm!=110 && imm!=159 && imm!=113 && imm!=114 && imm!=1 && imm!=2 && imm!=3 && imm!=4 && imm!=5 && imm!=6 && imm!=88 && imm!=89 && imm!=100 &&
                        imm!=81 && imm!=82 && imm!=83 && imm!=133 && (imm<7||imm>12) && imm!=79 && imm!=80 && imm!=13 && imm!=14 && imm!=15 && imm!=16 && imm!=27 && imm!=29 && imm!=30 && imm!=31 && imm!=111 && imm!=174 && (imm<32||imm>41) && (imm<95||imm>98) && imm!=137 && imm!=138 && imm!=170 && imm!=171 && imm!=160 && imm!=161 && imm!=162 && imm!=101 && imm!=102 && imm!=103 && imm!=119 && imm!=131 && imm!=154 && imm!=84 && imm!=155 && imm!=28 && imm!=107 && imm!=108 && imm!=129 && imm!=132 && imm!=147 && imm!=148 && imm!=149 && imm!=120 && imm!=121 && imm!=126 && imm!=127 && imm!=128 && imm!=167 && imm!=46 && imm!=42 && imm!=43 && imm!=44 && imm!=19 && imm!=25 && imm!=109 && imm!=45 && imm!=49 && imm!=50 && imm!=47 && imm!=48 && imm!=51 && imm!=52 && imm!=58 && imm!=56 && imm!=61 && imm!=59 && imm!=60 && imm!=85 && imm!=130 && imm!=150 && imm!=151 && imm!=152) {
            // Only selectors whose exact original case body was decoded onto an
            // owned native field are accepted. Every other selector, including a
            // negative one, refuses by name instead of silently pushing nothing.
            // Decoded and refused: 36 dereferences actor+1C.
            r.status=Status::UnsupportedActorField; return r;
        }
        if(op==0x154&&!context.actor_refs.self_reference){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==155&&!context.actor_refs.camera_reference){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==132&&!context.actor_refs.e0_reference){r.status=Status::MissingService;return r;}
        if(op==0x07&&(imm==154||imm==84)&&!context.actor_refs.root_reference){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==140&&!context.base_animation7d.primary_reference140){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==30&&!context.base_animation7d.current_reference30){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==31&&!context.base_animation7d.total_frames){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==145&&!context.secondary_animation.total){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==146&&!context.secondary_animation.read_blend){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==131&&!context.actor_refs.book_reference){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==119&&!context.actor_waypoint_link_backup.reference){r.status=Status::MissingService;return r;}
        if(op==0x07&&((imm>=32&&imm<=41)||imm==46||imm==42||imm==43||imm==44||imm==45||imm==153||imm==173)&&!context.actor_waypoint_link_backup.read){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==42&&!context.angle138.read){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==44&&!context.distance12c.read){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==43&&!context.distance12c.square_root){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==109&&(!context.distance12c.square_root||!context.angle138.read||!context.actor_waypoint_link_backup.read)){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==19&&!context.misc_words.read){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==137&&!context.scene_shared137.read){r.status=Status::MissingService;return r;}
        if(op==0x07&&(imm==18||imm==52||(imm>=7&&imm<=12)||imm==79||imm==80||(imm>=81&&imm<=83)||imm==167||imm==170||imm==101||imm==102||imm==103||imm==120||imm==121||imm==85||imm==130||(imm>=122&&imm<=124)||imm==136||imm==171||imm==133)&&!context.misc_words.read){r.status=Status::MissingService;return r;}
        if(op==0x07&&(imm==27||imm==28||imm==29||imm==107||imm==108)&&!context.actor_contact_halves.read){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==129&&!context.actor_refs.reference){r.status=Status::MissingService;return r;}
        if(op==0x07&&(imm==111||imm==113||imm==114||(imm>=163&&imm<=166))&&!context.save_words.read){r.status=Status::MissingService;return r;}
        if(op==0x07&&(imm==87||imm==176||imm==177)&&!context.save_words.read_byte){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==159&&!context.actor_refs.contact_reference159){r.status=Status::MissingService;return r;}
        if((op==0x07||op==0x1C||op==0x1E)&&imm==110&&!context.cell_zone.read){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm>=63&&imm<=73&&!context.primary_input.read){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==49&&!context.floor_c0.read_ceiling_word){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm>=95&&imm<=98&&!context.floor_c0.read_contact_slope){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==51&&!context.floor_c0.read_wall_angle){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==50&&!context.floor_c0.read_ceiling_surface){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==47&&!context.floor_c0.read_word){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==48&&!context.floor_c0.read_surface){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==58&&!context.floor_c0.read_word58){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==56&&!context.floor_c0.read_word56){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==61&&!context.floor_c0.read_word61){r.status=Status::MissingService;return r;}
        if(op==0x07&&(imm==59||imm==60)&&!context.floor_c0.read_byte){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm>=150&&imm<=152&&!context.direction_fields.read){r.status=Status::MissingService;return r;}
        if (op==0x07 && ((imm==88&&!context.level_identity.byte_82422_known)||
                          (imm==89&&!context.level_identity.half_82424_known))) {
            r.status=Status::MissingService; return r;
        }
        if (op==0x40) {
            // Source3C560 returns actor34/38/3C for1..3 and24/28/2C for4..6.
            // Other selectors need separately recovered actor/shared owners.
            if ((imm<115||imm>118)&&imm!=18&&imm!=8&&imm!=47&&imm!=55&&imm!=161&&imm!=162&&imm!=119&&imm!=129&&imm!=130&&imm!=131&&imm!=146&&imm!=137&&imm!=135&&imm!=125&&imm!=114&&(imm<163||imm>166)&&(imm<122||imm>124)&&imm!=160&&imm!=167&&imm!=170&&imm!=85&&imm!=157&&imm!=111&&imm!=0x34&&imm!=0x3d&&imm!=0x1a&&imm!=0x1b&&imm!=0x1c&&imm!=0x85&&imm!=0x86&&(imm<34||imm>38)&&(imm<1 || imm>6)) {
                r.status=(imm>=1 && imm<=0xAF) ? Status::UnsupportedService
                                               : Status::UnsupportedActorField;
                return r;
            }
        }
        if(op==0x40&&imm==137&&!context.scene_shared137.store){r.status=Status::MissingService;return r;}
        if(op==0x40&&imm==135&&!context.scene_shared_ba88.store){r.status=Status::MissingService;return r;}
        if((op==0x40||op==0x07)&&(imm==161||imm==162)&&!(op==0x40?context.scene_shared161.store!=nullptr:context.scene_shared161.read!=nullptr)){r.status=Status::MissingService;return r;}
        if(op==0x07&&imm==160&&!context.scene_e3_read.read){r.status=Status::MissingService;return r;} // r607 item 174
        if(op==0x40&&imm==125&&!context.category_mask_7d3f8.store){r.status=Status::MissingService;return r;}
        if(op==0x40&&(imm==18||imm==8||imm==47||imm==55||imm==167||imm==170||imm==85||(imm>=122&&imm<=124))&&!context.misc_words.store){r.status=Status::MissingService;return r;}
        if(op==0x40&&imm==157&&!context.save_control.store){r.status=Status::MissingService;return r;}
        if(op==0x40&&(imm==111||imm==114||(imm>=163&&imm<=166))&&!context.save_words.store){r.status=Status::MissingService;return r;}
        if(op==0x40&&imm==146&&!context.secondary_animation.write_blend){r.status=Status::MissingService;return r;}
        if(op==0x1AD&&!context.word_arena.allocate){r.status=Status::MissingService;return r;}
        if(op==0x18E&&!context.startup_block.intern){r.status=Status::MissingService;return r;}
        if(op==0x1F3&&!context.startup_block.allocate_unique){r.status=Status::MissingService;return r;}
        if((op==0x1A2||op==0x1AC||op==0x19A||op==0x19B)&&!context.startup_block.set_word){r.status=Status::MissingService;return r;}
        if(((op>=0x5D&&op<=0x62))&&!context.motion3d.move){r.status=Status::MissingService;return r;}
        if(op==0x1A7&&!context.particle_emit1a7.emit){r.status=Status::MissingService;return r;}
        if(op==0x1A8&&!context.particle_emit1a7.emit_at){r.status=Status::MissingService;return r;}
        if(op==0x1A9){
            if(!context.particle_emit1a7.emit_vector){r.status=Status::MissingService;return r;}
            for(unsigned i=0;i<3;++i)if(a.stack_kind[a.stack_size-1-i]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
        }
        if(op==0x1AA){
            if(!context.particle_emit1a7.emit_point_vector){r.status=Status::MissingService;return r;}
            for(unsigned i=0;i<6;++i)if(a.stack_kind[a.stack_size-1-i]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
        }
        if(op==0x1BC&&!context.misc_words.read){r.status=Status::MissingService;return r;}
        if(op==0xCC&&(!context.save_words.read||!context.save_words.store)){r.status=Status::MissingService;return r;}
        if(op==0x18C&&!context.startup_block.clear_textures){r.status=Status::MissingService;return r;}
        if((op==0x18B&&!context.startup_block.reset)||(op==0x190&&!context.startup_block.append)||(op==0x196&&!context.startup_block.set_triple)||(op==0x1A0&&!context.startup_block.set_byte44)||(((op>=0x19c&&op<=0x19f)||op==0x188)&&!context.startup_block.set_half)){r.status=Status::MissingService;return r;}
        if (op==0x0C) {
            // operand1 is a relative word offset based at the word after itself;
            // operand2 selects the original actor+A8 trigger slot (16 bytes each).
            const auto target=static_cast<std::int64_t>(after+1)+
                static_cast<std::int32_t>(script.words[after]);
            if (target<0 || static_cast<std::uint64_t>(target)+4>script.count) {
                r.status=Status::InvalidTarget; return r;
            }
            trigger_target=static_cast<std::size_t>(target);
            trigger_slot=script.words[after+1];
            if (trigger_slot>=max_trigger_slots) {
                r.status=Status::InvalidArgument; return r;
            }
            const auto continuation=static_cast<std::int64_t>(after+1)+
                static_cast<std::int32_t>(script.words[trigger_target+2]);
            if (continuation<0 || static_cast<std::uint64_t>(continuation)>=script.count) {
                r.status=Status::InvalidTarget; return r;
            }
            trigger_continuation=static_cast<std::size_t>(continuation);
            if (script.words[trigger_target]==0x10 && !context.random.draw) {
                r.status=Status::MissingService; return r;
            }
            // Reserve BEFORE RNG/storage/actor effects. This typed delivery
            // list is not the source actor's trigger-slot table. Real slot
            // admission remains independent; no artificial8-opcode barrier.
            if (r.triggers.size()==r.triggers.capacity()) {
                const auto capacity=r.triggers.capacity();
                const auto wanted=capacity?capacity+std::min(capacity,budget-capacity):std::min(initial_trigger_registration_reserve,budget);
                try {r.triggers.reserve(wanted);}
                catch(const std::bad_alloc&) {r.status=Status::ServiceOverflow;return r;}
            }
        }
        if ((op==0xBD||op==0x16C) && !context.random.draw) { r.status=Status::MissingService; return r; }
        if(op==0x1FB){
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer||a.stack_kind[a.stack_size-2]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if((std::uint32_t(a.stack[a.stack_size-1])>>12)>=3&&!context.random.draw){r.status=Status::MissingService;return r;}
        }
        if (op==0x07 && (imm==126||imm==127) &&
            (!context.progress || !context.progress->ready ||
             !context.progress_slots || !context.progress_slots->ready)) {
            r.status=Status::MissingService; return r;
        }
        if (op==0x1B9 && (!context.progress || !context.progress->ready ||
                          !context.progress_slots || !context.progress_slots->ready)) {
            r.status=Status::MissingService; return r;
        }
        if (op==0x1BA && (!context.progress||!context.progress->ready||
            (a.progress_slot_c2==0&&(!context.progress_slots||!context.progress_slots->ready)))) {
            r.status=Status::MissingService;return r;
        }
        if (op==0x54 && (a.stack_kind[a.stack_size-1]==ValueKind::SceneReference||static_cast<std::uint32_t>(a.stack[a.stack_size-1])!=0)) {
            // Original3EDB8 stores the popped value into actor+C8 and then reads
            // the loaded model header. Resolving the scene-relative DPSX offset
            // and reading that header is caller-owned data, so the level records
            // are an explicit service; a value that names no archive model
            // header refuses as BadReference instead of being stored blindly.
            if (!context.level) { r.status=Status::MissingService; return r; }
            hp1native::ActorResourceReference resolved;
            if (hp1native::resolve_actor_resource_reference(*context.level,
                    hp1native::ActorResourceReference::Kind::Model,
                    static_cast<std::uint32_t>(a.stack[a.stack_size-1]),resolved)
                    !=hp1native::ActorInstantiationStatus::Ok) {
                r.status=Status::BadReference; return r;
            }
            const auto* header=context.level->models[std::size_t(resolved.index)]
                .raw_header.data();
            // 3EDD8/3EDE0: actor+A0 bit0x20 = (model+5C !=0), a plain header word.
            bound_flag_a0_20=model_header_u32(header,0x5C)!=0;
            if (model_header_u32(header,0x54)==1) {
                // r607 item 219: 3EE24..3EE38 reads the u16 at (model+58)+0x12. The DPSX loader 0x18450 lays each model out
                // after its 0x68-byte header: +4C vertices (+48 * 8), +50 normals (+48 * 8), +58 = the +54 face records (20
                // bytes each), +64 bounds; so model+58 is the first face record (LevelModelRecord::face_data). Bit 0x100 of its
                // halfword +0x12 sets actor+9C bit 0x80.
                const auto& model=context.level->models[std::size_t(resolved.index)];
                if (model.face_data.size<20||std::uint64_t(model.face_data.offset)+0x14>context.level->dpsx.size()) { r.status=Status::BadReference; return r; }
                const auto* face=context.level->dpsx.data()+model.face_data.offset;
                bound_flag_9c_80=((std::uint32_t(face[0x12])|(std::uint32_t(face[0x13])<<8))&0x100u)!=0;
            }
        }
        // Operation0xD9 pre-commit qualification and commit. Original3E314 pops
        // the script entry from the actor's data stack (field4), consumes the
        // five inline descriptor words through3E230 and calls346B0, which
        // allocates and links the child. Every refusal below returns before the
        // entry or any parameter is consumed, so the actor stays exactly as it
        // was and the opcode/operands stay unconsumed. All61 real scenes use the
        // exact word0x000000D9 (2096 D9 words checked), which is what
        // decode_actor_d9 requires; the large-table dispatcher ignores the high
        // halfword, so a hypothetical nonzero one would refuse BadReference
        // rather than spawn.
        if (op==0xD9||op==0x93||op==0x1E8) {
            // Original3E314 loads the root actor from RAM78A1C and346B0 admits
            // the child into the original pool. The native VM owns neither, so
            // every member of the service is mandatory; an absent one is a named
            // MissingService refusal, never a guessed pool or free slot.
            if (!context.level || (!context.owned_spawn.apply && (!context.spawn.profile || !context.spawn.parent ||
                !context.spawn.capacity || !context.spawn.instance ||
                !context.spawn.link_effects))) {
                r.status=Status::MissingService; return r;
            }
            // Legacy output/capacity is a single snapshot. The owned service
            // instead uses its current allocator state for every birth.
            if (r.actor_spawned&&!context.owned_spawn.apply) { r.status=Status::ServiceOverflow; return r; }
            // decode_actor_d9 re-checks all six words against the level's own
            // DPSX payload, so the script view must be that level's script.
            std::size_t source=context.level->scripts.size();
            for (std::size_t i=0;i<context.level->scripts.size();++i)
                if (context.level->scripts[i].payload.offset==script.dpsx_byte_offset) {
                    source=i; break;
                }
            if (source==context.level->scripts.size()) {
                r.status=Status::BadReference; return r;
            }
            hp1native::ActorD9Descriptor descriptor;
            // r607: 0x93 / 0x1E8 (3E2AC / 3E380) are the same spawn with record flag 0 / 2 (list head / tail); owned path only.
            if (op!=0xD9&&!context.owned_spawn.apply) { r.status=Status::MissingService; return r; }
            const auto decoded=hp1native::decode_actor_spawn(*context.level,
                static_cast<std::uint32_t>(source),static_cast<std::uint32_t>(a.cursor),
                static_cast<std::uint32_t>(a.stack[a.stack_size-1]),static_cast<std::uint32_t>(op),descriptor);
            if (decoded!=hp1native::ActorInstantiationStatus::Ok) {
                r.status=spawn_refusal(decoded); return r;
            }
            // Original34AC0..34AF8 pops the parameters into locals[N-1..0], so
            // after the entry the new top of stack is parameters[N-1].
            if (a.stack_size<1u+descriptor.parameter_count) {
                r.status=Status::StackUnderflow; return r;
            }
            for (std::size_t i=0;i<descriptor.parameter_count;++i)
                if (a.stack_kind[a.stack_size-2-i]!=ValueKind::Integer) {
                    const auto at=a.stack_size-2-i;std::uint32_t raw=0;
                    if(!context.owned_spawn.apply){r.status=Status::BadReference;return r;}
                    if(a.stack_kind[at]==ValueKind::ActorReference){
                        if(!context.actor_refs.truth){r.status=Status::MissingService;return r;}
                        bool nonnull=false;
                        if(!context.actor_refs.truth(context.actor_refs.user,a.stack[at],a.stack_script[at],nonnull)){r.status=Status::BadReference;return r;}
                        // A qualified NULL is a legitimate raw pointer argument.
                        // Owned publisher revalidates/encodes and preserves its type.
                    }else if(a.stack_kind[at]!=ValueKind::SceneReference||!encodeScene(a.stack[at],a.stack_script[at],raw)){r.status=Status::BadReference;return r;}
                }
            std::array<std::int32_t,static_cast<std::size_t>(hp1native::max_instance_locals)>
                parameters{};
            for (std::size_t i=0;i<descriptor.parameter_count;++i)
                parameters[descriptor.parameter_count-1-i]=a.stack[a.stack_size-2-i];
            if(context.owned_spawn.apply){
                std::uint32_t id=0;
                if(!context.owned_spawn.apply(context.owned_spawn.user,a,descriptor,id)){r.status=Status::BadReference;return r;}
                if(id==UINT32_MAX){a.stack_size-=1u+descriptor.parameter_count;} // r607 item 146: pool full, 3466C dropped the spawn
                else{
                a.stack_size-=1u+descriptor.parameter_count;r.actor_spawned=true;r.actor_spawn_owned=true;++r.actor_spawn_count;
                r.spawned_actor_id=static_cast<std::int32_t>(id);r.spawn_instruction_word=a.cursor;}
            }else{
            hp1native::ActorInstance instance;
            hp1native::ActorD9LinkEffects effects;
            const auto built=hp1native::instantiate_actor_d9(*context.spawn.profile,
                *context.level,descriptor,*context.spawn.parent,parameters.data(),
                descriptor.parameter_count,*context.spawn.capacity,instance,effects);
            if (built!=hp1native::ActorInstantiationStatus::Ok) {
                r.status=spawn_refusal(built); return r;
            }
            // Commit: the child is in the caller's slot, the entry and every
            // parameter leave the data stack, and the link effects are published
            // for the caller to apply to its own list. D9 pushes no value.
            const auto spawned=instance.actor_id;
            *context.spawn.instance=std::move(instance);
            *context.spawn.link_effects=effects;
            a.stack_size-=1u+descriptor.parameter_count;
            r.actor_spawned=true;++r.actor_spawn_count;
            r.spawned_actor_id=spawned;
            r.spawn_instruction_word=a.cursor;
            r.spawn_link_effects=effects;
            }
        }
        // Operation0xEC pre-commit qualification. Original3E5A8 loads the root
        // actor global RAM78A1C and calls3E458(actor, root): unlink the
        // executing actor and re-insert it immediately after root. A null root
        // takes the other3E458 branch, which rewinds the instruction cursor by
        // one word and sets actor+9C bit2. Both outcomes are decided here and
        // nothing is committed until the dispatch below.
        bool list_move_retry=false, list_move_publish=false;
        const auto& list_apply=op==0x181?context.actor_list_181_apply:op==0x1E7?context.actor_list_1e7_apply:op==0x170?context.actor_list_170_apply:op==0x171?context.actor_list_171_apply:op==0xED?context.actor_list_ed_apply:context.actor_list_ec_apply;
        if((op==0x1E7||op==0x181)&&!list_apply.apply){r.status=Status::MissingService;return r;}
        const bool list_move_immediate=(op==0xEC||op==0x170||op==0x171||op==0xED||op==0x1E7||op==0x181)&&list_apply.apply;
        const auto& list_service=(op==0x170||op==0x171)?context.actor_list_171:context.actor_list;
        if ((op==0xEC || op==0x170 || op==0x171 || op==0xED)&&!list_move_immediate) {
            if (!list_service.ready) { r.status=(op==0xED||op==0x170)?Status::UnsupportedService:Status::MissingService; return r; }
            if (list_service.root_actor_id<0) {
                list_move_retry=true; // genuine original NULL root: retry later
            } else {
                if(op==0xED||op==0x170){r.status=Status::UnsupportedService;return r;}
                if (context.actor_id<0) { r.status=Status::InvalidArgument; return r; }
                if (list_service.root_actor_id==context.actor_id) {
                    // 3E4A4/3E4AC would make the actor its own neighbour.
                    r.status=Status::InvalidArgument; return r;
                }
                if (list_service.root_next_actor_id<0) {
                    // 3E4A0 dereferences root+0x0C unconditionally, so a tail
                    // anchor has no faithful native result.
                    r.status=Status::BadReference; return r;
                }
                if (r.list_move_count==max_actor_list_moves) {
                    r.status=Status::ServiceOverflow; return r;
                }
                list_move_publish=true;
            }
        }
        if (op==0x86 && !context.save_backup.copy) {
            r.status=Status::MissingService; return r;
        }
        if(op==0x1B6){
            if(!context.wall1b6.query){r.status=Status::MissingService;return r;}
            const auto result=context.wall1b6.query(context.wall1b6.user,a);
            if(result!=ActorFloorOutcome::Applied){r.status=result==ActorFloorOutcome::Unsupported?Status::UnsupportedService:Status::BadReference;return r;}
        }
        if(op==0xC0){
            if(!context.floor_c0.query){r.status=Status::MissingService;return r;}
            const auto floor=context.floor_c0.query(context.floor_c0.user,a);
            if(floor!=ActorFloorOutcome::Applied){r.status=floor==ActorFloorOutcome::Unsupported?Status::UnsupportedService:Status::BadReference;return r;}
        }
        if (op==0xB2) {
            const auto i=a.stack_size-1;
            if (a.stack_kind[i]!=ValueKind::ScriptReturn || a.stack_script[i]!=script.dpsx_byte_offset ||
                a.stack[i]<0 || static_cast<std::size_t>(a.stack[i])>script.count) {
                r.status=Status::BadReference; return r;
            }
            next=static_cast<std::size_t>(a.stack[i]);
        }
        std::int32_t id=0;
        if (op==0x173 || op==0x174 || op==0x175 || op==0x176) {
            if (!context.progress || !context.progress->ready ||
                !progress_id(a.stack[a.stack_size-needed],id) ||
                ((op==0x173 || op==0x175) &&
                 static_cast<std::size_t>(id)>=context.progress->scalars.size())) {
                r.status=Status::BadProgress; return r;
            }
        }
        if (op==0x02) {
            //3EAE4 consumes an unsigned count, then that many encoded records.
            //Only45/E2 low halves skip an additional raw word. 1C/44 branches
            //go directly to the loop counter, NOT the extra cursor store.
            const auto count=script.words[after];auto cursor=next;
            if (count>script.count-cursor) { r.status=Status::TruncatedOperand; return r; }
            for (std::uint32_t i=0;i<count;++i) {
                if (cursor==script.count) { r.status=Status::TruncatedOperand; return r; }
                const auto encoded_record=script.words[cursor++];
                const auto low=encoded_record&0xffffu;
                if (low==0x45 || low==0xE2) {
                    if (cursor==script.count) { r.status=Status::TruncatedOperand; return r; }
                    ++cursor;
                }
            }
            next=cursor;
        }
        if(op==0x88){a.flags|=0x40u;}
        if(op==0x89){a.flags&=~0x04000040u;} // 0x39480: 9C &= ~0x40 & 0xFBFFFFFF
        if (op==0xCF) {
            const auto target=static_cast<std::int64_t>(next)*4+signed_bits(script.words[after+1]);
            if (target<0 || static_cast<std::uint64_t>(target)>=script.count*4) {
                r.status=Status::InvalidTarget; return r;
            }
            a.debug_name_offset=static_cast<std::size_t>(target);a.debug_name_bound=true;
        }
        if(op==0x0A){std::int32_t token=0;std::uint32_t origin=0;
            if(!context.global_words.reference(context.global_words.user,globals,std::uint32_t(imm),token,origin)){r.status=Status::BadReference;return r;}
            push(token,ValueKind::GlobalWordReference,origin);
        }
        if(op==0x197||op==0x198||op==0x199||op==0x1A1){
            if(!context.particle_builder_scalar.set){r.status=Status::MissingService;return r;}
            const auto low=std::uint32_t(a.stack[a.stack_size-1])&65535u;
            const auto value=op==0x1A1?((std::uint32_t(a.stack[a.stack_size-1])>>12)&255u):op==0x199&&(low&0x8000u)?low|0xffff0000u:low;
            if(!context.particle_builder_scalar.set(context.particle_builder_scalar.user,op,value)){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        if(op==0x1BE||op==0x1BD||op==0x192||op==0x191||op==0x193||op==0x194||op==0x195){
            if(!context.particle_builder_vector.set){r.status=Status::MissingService;return r;}
            const auto convert=[&](std::int32_t value){const auto raw=std::uint32_t(value);
                if(op==0x194||op==0x195)return (raw>>12)&255u;
                if(op==0x193){const auto byte=raw&255u;return (byte&128u)?byte|0xffffff00u:byte;}
                const auto low=raw&65535u;if(op==0x1BD||op==0x1BE)return low;return (low&0x8000u)?low|0xffff0000u:low;};
            const auto x=convert(a.stack[a.stack_size-3]);
            const auto y=convert(a.stack[a.stack_size-2]);
            const auto z=convert(a.stack[a.stack_size-1]);
            if(!context.particle_builder_vector.set(context.particle_builder_vector.user,op,x,y,z)){r.status=Status::BadReference;return r;}
            a.stack_size-=3;
        }
        if(op==0x3C){
            // 0x3E11C: *(3C560(caller+0xE0, selector)) = popped. Only the current-waypoint words 34..38 are composed.
            if(imm<34||imm>38){r.status=Status::UnsupportedActorField;return r;}
            if(!context.actor_waypoint_link_backup.store_word_e0){r.status=Status::MissingService;return r;}
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.actor_waypoint_link_backup.store_word_e0(context.actor_waypoint_link_backup.user,a,std::uint16_t(imm),std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        if(op==0x1F7){
            if(!context.actor_refs.notify_e0){r.status=Status::MissingService;return r;}
            if(a.stack_kind[a.stack_size-1]!=ValueKind::ActorReference){r.status=Status::BadReference;return r;}
            if(!context.actor_refs.notify_e0(context.actor_refs.user,a,a.stack[a.stack_size-1],a.stack_script[a.stack_size-1])){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        if(op==0x1B4){
            // 0x40A18: pop y-source (top) then x-source; [0x7872C] = (top >> 12) + 128, [0x78728] = (second >> 12) + 256 (arithmetic shifts).
            if(!context.world_labels.set_anchor){r.status=Status::MissingService;return r;}
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer||a.stack_kind[a.stack_size-2]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            const auto y=std::int32_t(std::uint32_t(shift_right(a.stack[a.stack_size-1],12))+128u);
            const auto x=std::int32_t(std::uint32_t(shift_right(a.stack[a.stack_size-2],12))+256u);
            if(!context.world_labels.set_anchor(context.world_labels.user,x,y)){r.status=Status::BadProgress;return r;}
            a.stack_size-=2;
        }
        if(op==0x42){
            // 0x3ECA4: base = the actor's cursor pointer AFTER the fetch of this op (word index `after`); store to base + imm*4.
            if(!context.script_word_store42.store){r.status=Status::MissingService;return r;}
            const auto storedKind=a.stack_kind[a.stack_size-1];
            // r607 item 135: 0x3ECA4 stores the raw word; a 0x18E particle template / 0x1AD word buffer handle keeps its kind (M004 script 31).
            // r607 item 162: 0x3ECA4 also stores a raw actor pointer (M006 s3 word 1473: the iterator's +DC into script word 84, read back by
            // 0x05 for 0x1E5). The world's persistent reference bank keeps the token, as for an actor local.
            const bool typed=storedKind==ValueKind::ParticleTemplateReference||storedKind==ValueKind::WordArenaBufferReference||(storedKind==ValueKind::ActorReference&&a.stack_script[a.stack_size-1]==129u);
            if(storedKind!=ValueKind::Integer&&!typed){r.status=Status::BadReference;return r;}
            if(typed&&!context.script_word_store42.store_typed){r.status=Status::MissingService;return r;}
            const auto target=std::int64_t(after)+imm;
            if(target<0||std::uint64_t(target)>=script.count||
               !(typed?context.script_word_store42.store_typed(context.script_word_store42.user,std::uint32_t(target),std::uint32_t(a.stack[a.stack_size-1]),storedKind,a.stack_script[a.stack_size-1])
                      :context.script_word_store42.store(context.script_word_store42.user,std::uint32_t(target),std::uint32_t(a.stack[a.stack_size-1])))){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        if(op==0x153){
            if(!context.angle138.read||!context.actor_refs.position_xz){r.status=Status::MissingService;return r;}
            if(a.stack_kind[a.stack_size-2]!=ValueKind::ActorReference||a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            for(unsigned b=0;b<4;++b)if(a.rotation_known[4+b]!=1){r.status=Status::UnsupportedActorField;return r;}
        }
        if(op==0x6A||op==0xC1){
            if(!context.angle138.read||!context.root_field1c.read){r.status=Status::MissingService;return r;}
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            for(unsigned b=0;b<4;++b)if(a.rotation_known[4+b]!=1){r.status=Status::UnsupportedActorField;return r;}
        }
        if(op==0x69){
            // r607 item 101: 0x3A180 = the pitch half of 0x6B (45548(root+0x34, actor+0x34), only +0x24 turns); pops only the step.
            if(!context.motion3d.pitch||!context.root_field1c.read){r.status=Status::MissingService;return r;}
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            for(unsigned b=0;b<4;++b)if(a.rotation_known[b]!=1){r.status=Status::UnsupportedActorField;return r;}
        }
        if(op==0x6B){
            // r607: 0x3A258 = 0x6E toward the ROOT actor (45548(root+0x34, actor+0x34)); pops only the step.
            if(a.stack_size<1){r.status=Status::StackUnderflow;return r;}
            if(!context.angle138.read||!context.motion3d.pitch||!context.root_field1c.read){r.status=Status::MissingService;return r;}
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            for(unsigned b=0;b<8;++b)if(a.rotation_known[b]!=1){r.status=Status::UnsupportedActorField;return r;}
        }
        if(op==0x6C||op==0x6D||op==0x6E){
            if(!context.angle138.read){r.status=Status::MissingService;return r;}
            if((op==0x6C||op==0x6E)&&!context.motion3d.pitch){r.status=Status::MissingService;return r;}
            for(unsigned i=0;i<4;++i)if(a.stack_kind[a.stack_size-1-i]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            for(unsigned b=0;b<4;++b)if(a.rotation_known[(op==0x6C?0:4)+b]!=1){r.status=Status::UnsupportedActorField;return r;}
            if(op==0x6E)for(unsigned b=0;b<4;++b)if(a.rotation_known[b]!=1){r.status=Status::UnsupportedActorField;return r;}
        }
        if(op==0x10F||op==0x10E){
            const auto fn=op==0x10F?context.map_piece_swap10f.apply:context.map_piece_swap10f.revert;
            if(!fn){r.status=Status::MissingService;return r;}
            if(!fn(context.map_piece_swap10f.user,a)){r.status=Status::BadReference;return r;}
        }
        if(op==0xF9){
            if(!context.fade_request_f9.request){r.status=Status::MissingService;return r;}
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.fade_request_f9.request(context.fade_request_f9.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            --a.stack_size;
        }
        if(op==0x18F){
            if(!context.template_release_18f.copy){r.status=Status::MissingService;return r;}
            if(!context.template_release_18f.copy(context.template_release_18f.user,a.stack[a.stack_size-1],a.stack_script[a.stack_size-1])){std::fprintf(stderr,"REL18F branch false user=%p\n",context.template_release_18f.user);r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        if(op==0x18D){
            if(!context.template_copy_18d.copy){r.status=Status::MissingService;return r;}
            if(!context.template_copy_18d.copy(context.template_copy_18d.user,a.stack[a.stack_size-1],a.stack_script[a.stack_size-1])){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        if(op==0xB4){
            if(!context.root_b4.bind){r.status=Status::MissingService;return r;}
            if(!context.root_b4.bind(context.root_b4.user,a)){r.status=Status::BadReference;return r;}
        }
        if(op==0xC7){
            if(!context.player_c7.bind){r.status=Status::MissingService;return r;}
            if(!context.player_c7.bind(context.player_c7.user,a)){r.status=Status::BadReference;return r;}
        }
        if(op==0x14C){
            if(!context.collision14c.store){r.status=Status::MissingService;return r;}
            if(!context.collision14c.store(context.collision14c.user,std::uint32_t(a.stack[a.stack_size-2])&65535u)){r.status=Status::BadReference;return r;}
            a.stack_size-=3;
        }
        if(op==0x82){
            if(!context.field82.store){r.status=Status::MissingService;return r;}
            if(!context.field82.store(context.field82.user,a,std::uint32_t(a.stack[a.stack_size-1])&65535u)){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        if(op==0xD3){
            if(!context.half_triple_d3.store){r.status=Status::MissingService;return r;}
            const auto base=a.stack_size-3;
            if(!context.half_triple_d3.store(context.half_triple_d3.user,std::uint32_t(a.stack[base])&65535u,std::uint32_t(a.stack[base+1])&65535u,std::uint32_t(a.stack[base+2])&65535u)){r.status=Status::BadReference;return r;}
            a.stack_size-=3;
        }
        if(op==0xE9){
            if(!context.parent_pose_copye9.restore){r.status=Status::MissingService;return r;}
            if(!context.parent_pose_copye9.restore(context.parent_pose_copye9.user,a)){r.status=Status::BadReference;return r;}
        }
        if(op==0x1AB||op==0xF5){
            const auto& copy=op==0xF5?context.root_pose_copyf5:context.camera_pose_copy1ab;
            if(op==0xF5&&std::getenv("HP1_ROOTPOSE_LOG"))std::printf("ROOTPOSEF5 cursor=%u locals=%u pos=%d,%d,%d\n",unsigned(a.cursor),unsigned(a.local_count),a.position_q12[0],a.position_q12[1],a.position_q12[2]);
            if(!copy.restore){r.status=Status::MissingService;return r;}
            if(!copy.restore(copy.user,a)){r.status=Status::BadReference;return r;}
        }
        if(op==0x70){
            if(!context.pose_restore70.restore){r.status=Status::MissingService;return r;}
            if(!context.pose_restore70.restore(context.pose_restore70.user,a)){r.status=Status::BadReference;return r;}
        }
        if(op==0x71){
            if(!context.pose_backup71.copy){r.status=Status::MissingService;return r;}
            if(!context.pose_backup71.copy(context.pose_backup71.user,a)){r.status=Status::BadReference;return r;}
        }
        if(op==0xC6){
            if(!context.camera_c6.bind){r.status=Status::MissingService;return r;}
            if(!context.camera_c6.bind(context.camera_c6.user,a)){r.status=Status::BadReference;return r;}
        }
        if(op==0x135){
            if(!context.process_budget.increment){r.status=Status::MissingService;return r;}
            if(!context.process_budget.increment(context.process_budget.user)){r.status=Status::BadProgress;return r;}
        }
        if(op==0xE3){
            if(!context.scene_e3.store){r.status=Status::MissingService;return r;}
            if(!context.scene_e3.store(context.scene_e3.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            --a.stack_size;
        }
        if(op==0x1AD){std::int32_t token=0;std::uint32_t origin=0;
            const auto words=std::uint32_t(a.stack[a.stack_size-1])>>12;
            if(!context.word_arena.allocate(context.word_arena.user,words,token,origin)){r.status=Status::BadProgress;return r;}
            --a.stack_size;push(token,ValueKind::WordArenaBufferReference,origin);
        }
        if(op==0x1F3){std::int32_t token=0;std::uint32_t origin=0;
            if(!context.startup_block.allocate_unique(context.startup_block.user,token,origin)){r.status=Status::BadProgress;return r;}
            push(token,ValueKind::ParticleTemplateReference,origin);
        }
        if(op==0x18C){if(!context.startup_block.clear_textures(context.startup_block.user)){r.status=Status::BadProgress;return r;}}
        if(op==0x18E){std::int32_t token=0;std::uint32_t origin=0;
            if(!context.startup_block.intern(context.startup_block.user,token,origin)){r.status=Status::BadProgress;return r;}
            push(token,ValueKind::ParticleTemplateReference,origin);
        }
        if(op>=0x17A&&op<=0x17C){
            // 39A9C/39AC4/39AEC: current waypoint [actor+1C] +8/+A/+C.
            // The original stores a single halfword after SRA12 and AND0xFFF.
            const auto raw=std::uint32_t(a.stack[a.stack_size-1]);
            const auto value=std::uint16_t((raw>>12)&0xFFF);
            const auto field=std::uint16_t(8u+2u*(op-0x17Au));
            if(!context.actor_waypoint_link_backup.store_half(context.actor_waypoint_link_backup.user,a,field,value)){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        if(op==0x1A2||op==0x1AC||op==0x19A||op==0x19B){
            // raw popped word (0x4F3A8/0x4F3DC/0x4F1A8/0x4F1D0 pass it through unconverted)
            if(!context.startup_block.set_word(context.startup_block.user,std::uint16_t(op),std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            --a.stack_size;
        }
        if(op==0x1A7){
            if(!context.particle_emit1a7.emit(context.particle_emit1a7.user,a)){r.status=Status::BadProgress;return r;}
        }
        if(op==0xE6){
            // r607: 0x3803C pops limit L then value V; pushes sign(V) * min(|V|, L) with a SIGNED compare (|INT_MIN| stays negative)
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer||a.stack_kind[a.stack_size-2]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            const auto limit=std::int32_t(a.stack[a.stack_size-1]);const auto value=std::uint32_t(a.stack[a.stack_size-2]);
            const auto magnitude=std::int32_t(std::int32_t(value)<0?0u-value:value);
            const auto clamped=std::uint32_t(magnitude<limit?magnitude:limit);
            --a.stack_size;replace_integer(signed_bits(std::int32_t(value)<0?0u-clamped:clamped));
        }
        if(op==0xCC){
            // r607: 0x3AE9C: save word 0x82980 (= save base + 0x560, the lives counter read by selector 111):
            // if (unsigned) value <= 0x7FFF it becomes value + 0x1000; no operands
            std::uint32_t value=0;if(!context.save_words.read(context.save_words.user,0x560,value)){r.status=Status::BadProgress;return r;}
            if(value<=0x7fffu&&!context.save_words.store(context.save_words.user,0x560,value+0x1000u)){r.status=Status::BadProgress;return r;}
        }
        if(op==0x1BC){
            // r607: 0x40D48 copies the C5 point (+124/+128/+12C, the field 81/82/83 words) into the actor position +34/+38/+3C; no operands
            std::array<std::int32_t,3> point{};
            for(unsigned axis=0;axis<3;++axis)if(!context.misc_words.read(context.misc_words.user,std::int32_t(81+axis),point[axis])){r.status=Status::BadReference;return r;}
            a.position_q12=point;
        }
        if(op==0x1A8){
            // 0x4F644 pops z, y, x (raw words) into a stack vector, normalizes the builder (0x4D970) and emits at that point (0x4E0E8)
            const std::array<std::int32_t,3> point{{a.stack[a.stack_size-3],a.stack[a.stack_size-2],a.stack[a.stack_size-1]}};
            if(!context.particle_emit1a7.emit_at(context.particle_emit1a7.user,a,point)){r.status=Status::BadProgress;return r;}
            a.stack_size-=3;
        }
        if(op==0x1AA){
            // r607: 0x4F77C pops vz (top), vy, vx (LHU+sign) then z, y, x words; normalizes the builder and calls 0x4DBC8 at that point.
            const auto n=a.stack_size;
            const auto half=[&](unsigned at){return std::int32_t(std::int16_t(std::uint16_t(std::uint32_t(a.stack[at])&0xffffu)));};
            const std::array<std::int32_t,3> point{{a.stack[n-6],a.stack[n-5],a.stack[n-4]}};
            const std::array<std::int32_t,3> vector{{half(n-3),half(n-2),half(n-1)}};
            if(!context.particle_emit1a7.emit_point_vector(context.particle_emit1a7.user,a,point,vector)){r.status=Status::BadProgress;return r;}
            a.stack_size-=6;
        }
        if(op==0x1A9){
            // r607: 0x4F6D8 pops vz (top), vy, vx as LHU+sign halves, normalizes the builder (0x4D970) and emits from the actor position
            // (0x4E248: template offset/spread, then 0x4DBC8 with that vector).
            const auto half=[&](unsigned at){return std::int32_t(std::int16_t(std::uint16_t(std::uint32_t(a.stack[at])&0xffffu)));};
            const std::array<std::int32_t,3> vector{{half(a.stack_size-3),half(a.stack_size-2),half(a.stack_size-1)}};
            if(!context.particle_emit1a7.emit_vector(context.particle_emit1a7.user,a,vector)){r.status=Status::BadProgress;return r;}
            a.stack_size-=3;
        }
        if(op==0x188){
            // 0x4F384: gp+0x1306 (builder halfword +62) := (u16) popped word, no Q12 conversion.
            const auto value=std::uint16_t(std::uint32_t(a.stack[a.stack_size-1]));
            if(!context.startup_block.set_half(context.startup_block.user,op,value)){r.status=Status::BadProgress;return r;}
            --a.stack_size;
        }
        if(op>=0x19c&&op<=0x19f){
            const auto raw=std::uint32_t(a.stack[a.stack_size-1]);
            const auto value=std::uint16_t((raw>>12)&(op==0x19c?0x0fffu:0xffffu));
            if(!context.startup_block.set_half(context.startup_block.user,op,value)){r.status=Status::BadProgress;return r;}
            --a.stack_size;
        }
        if(op==0x1A0){
            const auto value=std::uint8_t(std::uint32_t(a.stack[a.stack_size-1])>>12);
            if(!context.startup_block.set_byte44(context.startup_block.user,value)){r.status=Status::BadProgress;return r;}
            --a.stack_size;
        }
        if(op==0x196){
            const auto n=a.stack_size;
            const auto first=std::uint8_t(std::uint32_t(a.stack[n-3])>>12);
            const auto second=std::uint8_t(std::uint32_t(a.stack[n-2])>>12);
            const auto third=std::uint8_t(std::uint32_t(a.stack[n-1])>>12);
            if(!context.startup_block.set_triple(context.startup_block.user,first,second,third)){r.status=Status::BadProgress;return r;}
            a.stack_size-=3;
        }
        if(op==0x18B){if(!context.startup_block.reset(context.startup_block.user)){r.status=Status::BadProgress;return r;}}
        if(op==0x190){if(!context.startup_block.append(context.startup_block.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}--a.stack_size;}
        if (op==0x48&&a.stack_kind[a.stack_size-1]!=ValueKind::SceneReference) { // SceneReference: item 120 branch below
            const auto top=a.stack_size-1;
            if(a.stack_kind[top]==ValueKind::GlobalWordReference){
                if(!context.global_words.subtract_q12(context.global_words.user,globals,a.stack[top],a.stack_script[top])){r.status=Status::BadReference;return r;}
            }else if(a.stack_kind[top]==ValueKind::ActorLocalReference){
                if(!context.actor_local_refs.subtract(context.actor_local_refs.user,a,a.stack[top],a.stack_script[top],4096u)){r.status=Status::BadReference;return r;}
            }else if(a.stack_kind[top]==ValueKind::SceneSharedWordReference){
                std::int32_t current=0;const auto& service=*scene_shared_service(context,a.stack[top]);
                if(!service.read(service.user,current)){r.status=Status::BadReference;return r;}
                if(!service.store(service.user,std::uint32_t(current)-4096u)){r.status=Status::BadProgress;return r;}
            }else if(!context.save_words.subtract_q12(context.save_words.user,std::uint32_t(a.stack[top]))){r.status=Status::BadProgress;return r;}
            --a.stack_size;
        }
        if ((op==0x47||op==0x48)&&a.stack_kind[a.stack_size-1]==ValueKind::SceneReference) {
            // r607 item 120: source 0x3EB74 / 0x3EBA0: lw (ref); addiu +-4096; sw (ref) on the script image word (self-modifying counter).
            const auto top=a.stack_size-1;const auto word=std::uint32_t((std::int64_t(a.stack[top])-std::int64_t(script.dpsx_byte_offset))/4);
            std::uint32_t current=0;
            if(!context.script_word_store42.read(context.script_word_store42.user,word,current)||
               !context.script_word_store42.store(context.script_word_store42.user,word,op==0x47?current+4096u:current-4096u)){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }else if (op==0x47) {
            const auto top=a.stack_size-1;
            if(a.stack_kind[top]==ValueKind::GlobalWordReference){
                if(!context.global_words.increment_q12(context.global_words.user,globals,a.stack[top],a.stack_script[top])){r.status=Status::BadReference;return r;}
            }else if(a.stack_kind[top]==ValueKind::ActorLocalReference){
                // Wrapped subtraction of -4096 is source3EB94 ADDIU+4096.
                // Existing local service validates owner/allocation and aliases.
                if(!context.actor_local_refs.subtract(context.actor_local_refs.user,a,a.stack[top],a.stack_script[top],0xfffff000u)){r.status=Status::BadReference;return r;}
            }else if(a.stack_kind[top]==ValueKind::SceneSharedWordReference){
                // Source 0x3EB8C..0x3EB9C on 0x7C6E4: wrapped +4096 of the owned same-world scalar; unknown value refuses.
                std::int32_t current=0;const auto& service=*scene_shared_service(context,a.stack[top]);
                if(!service.read(service.user,current)){r.status=Status::BadReference;return r;}
                if(!service.store(service.user,std::uint32_t(current)+4096u)){r.status=Status::BadProgress;return r;}
            }else if(!context.save_words.add_q12(context.save_words.user,std::uint32_t(a.stack[top]))){r.status=Status::BadProgress;return r;}
            --a.stack_size;
        }
        if (op==0x0B) {
            if(imm==35){std::int32_t token=0;std::uint32_t origin=0;
                if(!context.actor_waypoint_link_backup.word_reference(context.actor_waypoint_link_backup.user,a,token,origin)){r.status=Status::BadReference;return r;}
                push(token,ValueKind::WaypointWordReference,origin);
            }else if(imm==37){std::int32_t token=0;std::uint32_t origin=0;
                // r607 item 181: write table selector 37 = &(current waypoint + 0x14), the waypoint Y word that 0x40/37 stores. The
                // borrowed waypoint token is the 0x0B/35 one; the origin 0x00770037 names the +0x14 word (only 0x1C3 / 0x1C4 take it).
                if(!context.actor_waypoint_link_backup.word_reference(context.actor_waypoint_link_backup.user,a,token,origin)){r.status=Status::BadReference;return r;}
                push(token,ValueKind::WaypointWordReference,0x00770037u);
            }else if((imm>=1&&imm<=6)||imm==27||imm==28||imm==133||imm==61||imm==18){std::int32_t token=0;std::uint32_t origin=0;if(!context.actor_field_words.self_reference(context.actor_field_words.user,a,imm,token,origin)){r.status=Status::BadReference;return r;}push(token,ValueKind::ActorFieldWordReference,origin);}
            else if(imm==26)push(1,ValueKind::ActorFieldWordReference,0x001c001au); // &actor.A4 (own typed category word); origin 0x1C001A = self typed A4, never a bank token
            else if(imm>=115&&imm<=118)push(std::int32_t(resource_shared_address(unsigned(imm))),ValueKind::SceneSharedWordReference,0);
            else if(imm==137)push(0x7C6E4,ValueKind::SceneSharedWordReference,0);
            else if(imm==135)push(0x7BA88,ValueKind::SceneSharedWordReference,0);
            // r607 item 119: 163..166 = write table 0x3C834.. -> 0x82808 / 0C / 10 / 14 = save image +0x3E8 / 3EC / 3F0 / 3F4.
            else if(imm>=163&&imm<=166)push(0x3e8+4*(imm-163),ValueKind::CanonicalSaveWordReference,0);
            // r607 item 167: 113 = 0x3C6C0 -> 0x827FC (save +0x3DC), the word item 112 already reads raw through the getter.
            else push(imm==114?0x3d8:imm==113?0x3dc:0x3e4,ValueKind::CanonicalSaveWordReference,0); // r607 item 101: 114 = 0x3C6CC -> 0x827F8 (save +0x3D8)
        }
        if (op==0x86) {
            if (!context.save_backup.copy(context.save_backup.user,context.progress)) {
                r.status=Status::BadProgress; return r;
            }
            //42078 returns4000 in V0, but36F78 reloads actor9C. Do not turn
            //that dead register value into actor flags, a yield, or stack data.
        }
        if (op==0xE8 || op==0xF2 || op==0x1DF || op==0x1E0 || op==0x167 || op==0x107) { // r607 item 101: 0x107 = 0xF2 literal with the 0x167 prompt words
            const bool fixed=op==0x1DF || op==0x1E0 || op==0x167;
            const auto source=fixed ? a.stack[a.stack_size-1]:signed_bits(script.words[after]);
            if (!fixed || source>0) {
                const auto index=fixed ? static_cast<std::int64_t>(source/4096)-1:static_cast<std::int64_t>(source);
                if (index<0 || static_cast<std::uint64_t>(index)>=context.dialogue_string_count) {
                    r.status=Status::InvalidDialogue; return r;
                }
                if (r.event_count==max_events) { r.status=Status::EventOverflow; return r; }
                r.events[r.event_count++]={op==0xE8 || op==0x1DF ? DialogueChannel::Narration:DialogueChannel::Dialogue,
                    static_cast<std::uint32_t>(index),source,a.cursor,info->original_handler,r.dialogue_owner};
                r.events[r.event_count-1].modal_counter_known=true;
                r.events[r.event_count-1].modal_counter=static_cast<std::uint32_t>(globals.script_frame_counter);
            }
            if (fixed) --a.stack_size;
        } else if(op==0x10D){
            // r607 item 131: 0x52EF0: dialogue struct 0x7C0E8 byte +0 := 0; 526EC (voice still playing) -> 5279C (stop the voice,
            // +5B4 := -1, +5B8 := 0). Emitted as a dialogue-window event, applied by the caller to the staged window after the tick.
            if (r.event_count==max_events) { r.status=Status::EventOverflow; return r; }
            r.events[r.event_count++]={DialogueChannel::Dialogue,0u,0,a.cursor,info->original_handler,r.dialogue_owner};
        } else if(op==0x1C1){
            if(!context.actor_refs.clear_flags(context.actor_refs.user,a,a.stack[a.stack_size-1],a.stack_script[a.stack_size-1])){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if(op==0x189||op==0x18A||op==0x1E9||op==0x1EA){
            const auto outcome=context.actor_iterator.apply(context.actor_iterator.user,a,op);
            if(outcome!=ActorIteratorOutcome::Applied){
                r.status=outcome==ActorIteratorOutcome::Underflow?Status::StackUnderflow:
                    outcome==ActorIteratorOutcome::Overflow?Status::StackOverflow:
                    outcome==ActorIteratorOutcome::Unavailable?Status::MissingService:Status::BadReference;
                return r;
            }
        } else if(op==0x1F8){
            if(!context.story_1f8.load(context.story_1f8.user,std::uint32_t(a.stack[a.stack_size-1])>>12)){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if (op==0x109) {
            if(context.dialogue_109.bind){
                if(!context.dialogue_109.bind(context.dialogue_109.user,a)){r.status=Status::BadReference;return r;}
                r.dialogue_owner_applied=true;
            }
            r.dialogue_owner_assigned=true; r.dialogue_owner=context.actor_id;
        } else if (op==0x04) {
            const auto i=static_cast<std::size_t>(imm); push(a.locals[i],a.local_kind[i],a.local_script[i]);
        } else if (op==0x06) {const auto i=static_cast<std::size_t>(imm);push(globals.values[i],globals.value_kind[i],globals.value_origin[i]);}
        else if (op==0x41) {
            const auto i=static_cast<std::size_t>(imm), j=--a.stack_size;
            a.locals[i]=a.stack[j]; a.local_kind[i]=a.stack_kind[j]; a.local_script[i]=a.stack_script[j];
        } else if (op==0x43) {const auto i=static_cast<std::size_t>(imm);const auto j=--a.stack_size;globals.values[i]=a.stack[j];globals.value_kind[i]=a.stack_kind[j];globals.value_origin[i]=a.stack_script[j];}
        else if(op==0x08){
            std::int32_t reference=0;std::uint32_t origin=0;
            if(!context.actor_local_refs.reference(context.actor_local_refs.user,a,imm,reference,origin)){r.status=Status::BadReference;return r;}
            push(reference,ValueKind::ActorLocalReference,origin);
        }else if(op==0x1C3||op==0x1C4){
            const auto ref=a.stack_size-2;
            const auto amount=std::uint32_t(a.stack[ref+1]);
            bool applied=false;
            if(a.stack_kind[ref]==ValueKind::SceneReference){
                const auto word=std::uint32_t((std::int64_t(a.stack[ref])-std::int64_t(script.dpsx_byte_offset))/4);
                std::uint32_t current=0;
                applied=context.script_word_store42.read(context.script_word_store42.user,word,current)&&
                        context.script_word_store42.store(context.script_word_store42.user,word,op==0x1C3?current+amount:current-amount);
            }else if(a.stack_kind[ref]==ValueKind::CanonicalSaveWordReference){
                // r607 item 167: 40E0C / 40E44 on a save-image word reference (0x0B/113 = save +0x3DC): lw; addu / subu a1; sw (raw).
                std::uint32_t current=0;
                applied=context.save_words.read(context.save_words.user,std::uint32_t(a.stack[ref]),current)&&
                        context.save_words.store(context.save_words.user,std::uint32_t(a.stack[ref]),op==0x1C3?current+amount:current-amount);
            }else if(a.stack_kind[ref]==ValueKind::WaypointWordReference){
                // r607 item 181: 40E0C / 40E44 (lw; addu / subu; sw) on &(waypoint + 0x14). Exact only while the borrowed waypoint
                // is still the actor's CURRENT one (T1L7M002..4: 0x0B 37; push 0x800; 0x1C3 back to back): re-borrow and compare,
                // then read / store through the selector-37 current-waypoint services (the 0x07/37 and 0x40/37 paths).
                std::int32_t token=0,current=0;std::uint32_t origin=0;
                applied=a.stack_script[ref]==0x00770037u&&context.actor_waypoint_link_backup.word_reference&&context.actor_waypoint_link_backup.read&&context.actor_waypoint_link_backup.store_word&&
                        context.actor_waypoint_link_backup.word_reference(context.actor_waypoint_link_backup.user,a,token,origin)&&token==a.stack[ref]&&
                        context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,37,current)&&
                        context.actor_waypoint_link_backup.store_word(context.actor_waypoint_link_backup.user,a,37,op==0x1C3?std::uint32_t(current)+amount:std::uint32_t(current)-amount);
            }else if(a.stack_kind[ref]==ValueKind::GlobalWordReference){
                applied=context.global_words.add_raw(context.global_words.user,globals,a.stack[ref],a.stack_script[ref],op==0x1C3?amount:0u-amount);
            }else if(a.stack_kind[ref]==ValueKind::ActorFieldWordReference){
                applied=context.actor_field_words.add_pose(context.actor_field_words.user,a,a.stack[ref],a.stack_script[ref],op==0x1C3?amount:0u-amount);
            }else{
                applied=context.actor_local_refs.subtract(context.actor_local_refs.user,a,a.stack[ref],a.stack_script[ref],op==0x1C3?0u-amount:amount);
            }
            if(!applied){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        }
        else if(op==0x1C5&&a.stack_kind[a.stack_size-2]==ValueKind::GlobalWordReference){ // r607 item 177
            const auto ref=a.stack_size-2;
            if(!context.global_words.multiply_q12(context.global_words.user,globals,a.stack[ref],a.stack_script[ref],a.stack[ref+1])){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        }
        else if(op==0x1C5){
            const auto ref=a.stack_size-2;
            if(!context.actor_local_refs.multiply_q12(context.actor_local_refs.user,a,a.stack[ref],a.stack_script[ref],a.stack[ref+1])){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        }
        else if(op==0x1C7||op==0x1C8){
            const auto ref=a.stack_size-2;
            if(!context.actor_local_refs.shift_word(context.actor_local_refs.user,a,a.stack[ref],a.stack_script[ref],std::uint32_t(a.stack[ref+1]),op==0x1C8)){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        }
        else if(op==0x9B){
            std::int32_t value=0;if(!context.audio_position9b.query(context.audio_position9b.user,a.stack[a.stack_size-1],value)){r.status=Status::BadReference;return r;}replace_integer(value);
        }
        else if(op==0x121){
            std::int32_t value=0;
            if(!context.audio_query121.query(context.audio_query121.user,a.stack[a.stack_size-1],value)){r.status=Status::BadReference;return r;}
            --a.stack_size;push(value);
        }
        else if(op==0xE1){
            if(!context.sound_volume_e1.set(context.sound_volume_e1.user,a.stack[a.stack_size-2],a.stack[a.stack_size-1])){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        }
        else if(op==0x202){
            const auto base=a.stack_size-3;
            if(!context.world_labels.project(context.world_labels.user,a.stack[base],a.stack[base+1],a.stack[base+2])){r.status=Status::BadReference;return r;}
            a.stack_size-=3;
        }
        else if(op==0x136){
            if(!context.collision_c4.remove(context.collision_c4.user,a,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        else if(op==0x03){
            auto cursor=std::uint64_t(after)+1;
            for(std::uint32_t i=0;i<script.words[after];++i){const auto skipped=script.words[cursor]&0xffffu;cursor+=(skipped==0x45||skipped==0xE2)?2:1;}
            if(!context.debug_line.advance(context.debug_line.user)){r.status=Status::BadProgress;return r;}
            next=std::size_t(cursor);
        }
        else if(op==0x8B){
            a.flags|=0x12u; // r607: 0x3BA2C: bit 0x10 disables the script (0x36F00) from the next frame; bit 2 ends this one
        }
        else if(op==0xA6){
            a.flags&=0xfffb5fffu; // r607: 0x3BA60
        }
        else if(op==0x7F){
            if(!context.base_animation7d.clear(context.base_animation7d.user,a)){r.status=Status::BadReference;return r;}
        }
        else if(op==0x18){
            std::int32_t value=0;ValueKind kind=ValueKind::Integer;std::uint32_t origin=0;
            if(!context.parent_locals.read(context.parent_locals.user,a,std::uint32_t(imm),value,kind,origin)){r.status=Status::BadReference;return r;}
            push(value,kind,origin);
        }
        else if(op==0x19){
            std::int32_t token=0;std::uint32_t origin=0;
            if(!context.parent_locals.reference(context.parent_locals.user,a,std::uint32_t(imm),token,origin)){r.status=Status::BadReference;return r;}
            push(token,ValueKind::ActorLocalReference,origin);
        }
        else if(op==0x3E){
            if(!context.parent_locals.write(context.parent_locals.user,a,std::uint32_t(imm),a.stack[a.stack_size-1])){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        else if(op==0x0D||op==0x0E||op==0x0F){
            if(!context.trigger_slot_word.update(context.trigger_slot_word.user,a,std::uint32_t(imm),op==0x0D?0u:op==0x0E?1u:2u)){r.status=Status::BadReference;return r;}
        }
        else if(op==0x09){
            push(std::int32_t(std::int64_t(script.dpsx_byte_offset)+4ll*std::int64_t(after)+4ll*imm),ValueKind::SceneReference,std::uint32_t(context.scene_references.owner));
        }
        else if(op==0x1AE){
            if(!context.word_arena.release(context.word_arena.user,a.stack[a.stack_size-1],a.stack_script[a.stack_size-1])){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        else if(op==0x1EC){
            // 41F88: no operands; the save point opens the save screen (native-save-screen.h, world-owned).
            if(!context.save_screen.open(context.save_screen.user)){r.status=Status::BadReference;return r;}
        }
        else if(op==0x203){
            if(!context.story_1f8.close(context.story_1f8.user,std::uint32_t(a.stack[a.stack_size-1])>>12)){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        else if(op==0x13D){
            // 3F45C pops z (top), y, x and pushes the record address or 0 (a raw word; only 0x13E and zero tests consume it).
            const std::array<std::int32_t,3> position{a.stack[a.stack_size-3],a.stack[a.stack_size-2],a.stack[a.stack_size-1]};std::uint32_t record=0;
            if(!context.scene_lights.find(context.scene_lights.user,position,record)){r.status=Status::BadReference;return r;}
            a.stack_size-=2;a.stack[a.stack_size-1]=std::int32_t(record);a.stack_kind[a.stack_size-1]=ValueKind::Integer;a.stack_script[a.stack_size-1]=0;
        }
        else if(op==0x13E){
            // 3F5B4 pops the intensity (top) then the record address; record+0x1C and the map relight (55F3C) are presentation only.
            if(!context.scene_lights.set(context.scene_lights.user,std::uint32_t(a.stack[a.stack_size-2]),a.stack[a.stack_size-1])){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        }
        else if(op==0x1B2){
            std::int32_t value=0;const auto id=(std::uint32_t(a.stack[a.stack_size-1])>>12)-1u;
            if(!context.world_labels.string_number(context.world_labels.user,id,value)){r.status=Status::BadReference;return r;}
            a.stack[a.stack_size-1]=value;a.stack_kind[a.stack_size-1]=ValueKind::Integer;a.stack_script[a.stack_size-1]=0;
        }
        else if(op==0xFA){
            if(!context.fade_request_fa.request(context.fade_request_fa.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::UnsupportedService;return r;}
            --a.stack_size;
        }
        else if(op==0x172){
            const auto at=a.stack_size;
            if(!context.scene_transition172.request(context.scene_transition172.user,std::uint32_t(a.stack[at-3]),std::uint32_t(a.stack[at-2]),std::uint32_t(a.stack[at-1]))){r.status=Status::UnsupportedService;return r;}
            a.stack_size-=3;
        }
        else if(op==0x150){
            // r607: 0x379C8: inline word != 0 -> 2A538 (789D0 := 1, BEC/BF0/BF4/BF8 := 0), else 2A55C (789D0 := 0).
            if(script.words[after]){globals.screen_overlay.enabled=1;globals.screen_overlay.words.fill(0);}
            else globals.screen_overlay.enabled=0;
        }
        else if(op==0x151){
            // r607: 0x37A10 -> 2A56C: BF8 := top >> 12, BF4 := next, BF0 := next, BEC := bottom (all SRL).
            const auto at=a.stack_size;auto& w=globals.screen_overlay.words;
            w[3]=std::uint32_t(a.stack[at-1])>>12;w[2]=std::uint32_t(a.stack[at-2])>>12;w[1]=std::uint32_t(a.stack[at-3])>>12;w[0]=std::uint32_t(a.stack[at-4])>>12;
            a.stack_size-=4;
        }
        else if(op==0x152){
            const auto at=a.stack_size;
            if(!context.actor_lights.add(context.actor_lights.user,a,std::uint32_t(a.stack[at-3])>>12,a.stack[at-2],std::uint32_t(a.stack[at-1])>>12)){r.status=Status::BadReference;return r;}
            a.stack_size-=3;
        }
        else if(op==0x1B7||op==0x1B8){
            // r607: 0x37EF4 (read) / 0x37E2C (store): +0x152 == 0 -> 16E48 allocates a scalar id into it; then 17054 pushes the signed
            // byte << 12, or 16F34 stores (popped >> 12, SRA) as a byte. All staged: a refused step consumes no cursor or storage.
            std::uint16_t slot=0;
            if(!context.actor_refs.progress_slot152(context.actor_refs.user,false,slot)){r.status=Status::BadReference;return r;}
            auto nextProgress=*context.progress;auto nextAllocation=*context.progress_slots;const bool allocate=slot==0;
            if(allocate){std::int32_t id=0;if(!allocate_progress_scalar(nextProgress,nextAllocation,id)){r.status=Status::BadProgress;return r;}slot=std::uint16_t(id);}
            if(slot>=nextProgress.scalars.size()){r.status=Status::BadProgress;return r;}
            if(op==0x1B8)nextProgress.scalars[slot]=std::int8_t(std::uint8_t(std::uint32_t(a.stack[a.stack_size-1]>>12)));
            if(allocate&&!context.actor_refs.progress_slot152(context.actor_refs.user,true,slot)){r.status=Status::BadReference;return r;}
            const std::int32_t read=std::int32_t(std::uint32_t(std::int32_t(nextProgress.scalars[slot]))<<12);
            *context.progress=nextProgress;*context.progress_slots=nextAllocation;
            if(op==0x1B8)--a.stack_size;else push(read);
        }
        else if(op==0x1B5){
            apply_hud_panel_setting(globals.hud_panel,std::uint32_t(a.stack[a.stack_size-2])>>12,std::uint32_t(a.stack[a.stack_size-1])>>12);
            a.stack_size-=2;
        }
        else if(op==0x207){
            const auto at=a.stack_size;const auto byteOf=[](std::int32_t v){return std::uint8_t((std::uint32_t(v)>>12)&0xffu);};
            if(!context.actor_refs.set_bytes158(context.actor_refs.user,a.stack[at-4],a.stack_script[at-4],byteOf(a.stack[at-3]),byteOf(a.stack[at-2]),byteOf(a.stack[at-1]))){r.status=Status::BadReference;return r;}
            a.stack_size-=4;
        }
        else if(op==0x1EE){
            if(!context.world_labels.left_text(context.world_labels.user,script.words[after])){r.status=Status::BadReference;return r;}
        }
        else if(op==0x208){
            // r607: 0x40A60: n <= 0 -> 4096 without a string read; else string (n >> 12) - 1 (SRA), empty -> 4096 else 0.
            const auto n=a.stack[a.stack_size-1];bool empty=true;
            if(n>0&&!context.world_labels.string_empty(context.world_labels.user,std::uint32_t((n>>12)-1),empty)){r.status=Status::BadReference;return r;}
            replace_integer(empty?4096:0);
        }
        else if(op==0x1F0||op==0x1F1){
            // r607 item 183: 0x408BC / 0x4099C = 0x1EE / 0x1EF with the string number POPPED: (word SRA 12) - 1 (as 0x1E1 / 0x407D0),
            // 406D8 string, left / right aligned draw at the label anchor, anchor reset (T1L1M000 script 2 words 79..167).
            const auto word=a.stack[a.stack_size-1];
            const auto scaled=word>=0?word/4096:-std::int32_t((-std::int64_t(word)+4095)/4096);
            const auto id=std::uint32_t(scaled)-1u;
            if(!(op==0x1F0?context.world_labels.left_text:context.world_labels.right_text)(context.world_labels.user,id)){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        else if(op==0x1EF){
            // r607: 0x40928: inline string index, 406D8 string, drawn at anchor x - width (not width/2), then anchor reset (406C0).
            if(!context.world_labels.right_text(context.world_labels.user,script.words[after])){r.status=Status::BadReference;return r;}
        }
        else if(op==0x1B3||op==0x1E1){
            std::uint32_t id=0;
            if(op==0x1E1){
                //407D0: SRA12 then ADDIU -1; same406D8/centered draw/reset
                //as1B3. Negative/out-of-scene IDs are rejected by the owned
                //label/string service, never replaced with a default string.
                const auto word=a.stack[a.stack_size-1];
                const auto scaled=word>=0?word/4096:-std::int32_t((-std::int64_t(word)+4095)/4096);
                id=std::uint32_t(scaled)-1u;
            }else{id=script.words[after];}
            if(!context.world_labels.centered_text(context.world_labels.user,id)){r.status=Status::BadReference;return r;}
            if(op==0x1E1){--a.stack_size;}
        }
        else if(op==0x1C0){
            if(!context.projection1c0.set_scale_q12(context.projection1c0.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::UnsupportedService;return r;}
            --a.stack_size;
        }
        else if(op==0x201){
            if(!context.scene_transition201.request(context.scene_transition201.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::UnsupportedService;return r;}
            --a.stack_size;
        }
        else if(op==0xD0){
            if(!context.sound_startd0.start(context.sound_startd0.user,a,a.stack[a.stack_size-1],0x7Fu)){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        else if(op==0x98){
            if(!context.sound_stop98.stop(context.sound_stop98.user,a,a.stack[a.stack_size-1])){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        else if(op==0xA7){
            // 0x38D08: id, volume word (>>12 logical), pitch word (top); the 0xD0 front-end request, no result.
            if(!context.sound_starta7.start(context.sound_starta7.user,a,a.stack[a.stack_size-3],std::uint32_t(a.stack[a.stack_size-2])>>12,a.stack[a.stack_size-1])){r.status=Status::BadReference;return r;}
            a.stack_size-=3;
        }
        else if(op==0x9D){
            // 0x391C4: same as 0x99 but on audio manager 1 (a1=1); pops the id and pushes the 4CD3C channel (-1 on skip).
            std::int32_t value=0;
            if(!context.sound_start9d.start(context.sound_start9d.user,a,a.stack[a.stack_size-1],0x7Fu,value)){r.status=Status::BadReference;return r;}
            --a.stack_size;push(value);
        }
        else if(op==0x9A){
            // r607 item 129: 0x39120 = 0x391C4 (0x9D) without the result push: pop the id; mode 6 / id -1 -> nothing; else the same
            // 3879C(actor, 1, 4, id, 127, 0) request + 4CD3C(AF, 0x7C89C) start, B8 |= 1 << channel. The channel is discarded.
            std::int32_t value=0;
            if(!context.sound_start9d.start(context.sound_start9d.user,a,a.stack[a.stack_size-1],0x7Fu,value)){r.status=Status::BadReference;return r;}
            --a.stack_size;
        }
        else if(op==0xD1){
            std::int32_t value=0;
            if(!context.sound_startde.start(context.sound_startde.user,a,a.stack[a.stack_size-1],127,value)){r.status=Status::BadReference;return r;}
            --a.stack_size;push(value);
        }
        else if(op==0xDE){
            std::int32_t value=0;
            if(!context.sound_startde.start(context.sound_startde.user,a,a.stack[a.stack_size-2],std::uint32_t(a.stack[a.stack_size-1])>>12,value)){r.status=Status::BadReference;return r;}
            a.stack_size-=2;push(value);
        }
        else if(op==0xDD){
            // 0x38B6C: top = volume word (>>12 logical), second = sound id; otherwise the 0xD0 path, no result.
            if(!context.sound_startd0.start(context.sound_startd0.user,a,a.stack[a.stack_size-2],std::uint32_t(a.stack[a.stack_size-1])>>12)){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        }
        else if(op==0x9C||op==0x9E){
            std::int32_t value=0;
            const auto user=op==0x9C?context.sound_resume9c.user:context.sound_resume9e.user;
            const auto resume=op==0x9C?context.sound_resume9c.resume:context.sound_resume9e.resume;
            if(!resume(user,a,a.stack[a.stack_size-2],std::uint32_t(a.stack[a.stack_size-1]),value)){r.status=Status::BadReference;return r;}
            a.stack_size-=2;push(value);
        }
        else if(op==0x99){
            std::int32_t value=0;
            if(!context.sound_start99.start(context.sound_start99.user,a,a.stack[a.stack_size-1],value)){r.status=Status::BadReference;return r;}
            --a.stack_size;push(value);
        }
        else if (op==0x44) push(imm);
        else if (op==0x45) push(signed_bits(script.words[after]));
        else if (op==0x2A) {
            if(imm)a.flags|=0x20u;else a.flags&=~std::uint32_t{0x20};
        }
        else if (op==0x2E) { // 0x3AF6C: +9C |= 0x10000000
            if(imm)a.flags|=0x10000000u;else a.flags&=~std::uint32_t{0x10000000};
        }
        else if (op==0x32) { // 0x3813C: +9C |= 0x80000000
            if(imm)a.flags|=0x80000000u;else a.flags&=~std::uint32_t{0x80000000};
        }
        else if (op==0x33) { // 0x380DC: +A0 |= 0x100
            if(imm)a.flags_a0|=0x100u;else a.flags_a0&=~std::uint32_t{0x100};
        }
        else if (op==0x34) { // 0x3810C: +A0 |= 0x200000
            if(imm)a.flags_a0|=0x200000u;else a.flags_a0&=~std::uint32_t{0x200000};
        }
        else if (op==0x2C||op==0x2D||op==0x35||op==0x36) { // source handlers are empty (jr ra)
        }
        else if (op==0x01) { // 0x3B6A8: imm!=0 -> +9C |= 0x01000000, else &= 0xFEFFFFFF
            if(imm)a.flags|=0x01000000u;else a.flags&=~std::uint32_t{0x01000000};
        }
        else if (op==0x2F) {
            if (imm) a.flags_a0|=0x10000; else a.flags_a0&=~std::uint32_t{0x10000};
        } else if(op==0x137){
            if(script.words[after])a.flags_a0|=0x400000u;
            else a.flags_a0&=~0x400000u;
        } else if (op==0x31) {
            if (imm) a.flags_a0|=2; else a.flags_a0&=~std::uint32_t{2};
        } else if (call) {
            push(static_cast<std::int32_t>(after),ValueKind::ScriptReturn,script.dpsx_byte_offset);
            if (op==0x10) a.flags|=2;
        } else if (op==0xB2) --a.stack_size;
        else if(op==0x17){--a.stack_size;}
        else if (branch) {
            if (op==0x12 || op==0x14 || op==0x15||op==0x13) --a.stack_size;
            if (op==0x12 || op==0x13 || op==0x2B) a.flags|=2;
        } else if(op==0x1CA){
            const auto first=a.stack_size-3;
            const auto low=a.stack[first],value=a.stack[first+1],high=a.stack[first+2];
            a.stack_size-=2;
            replace_integer(value>=low&&value<=high?4096:0);
        } else if(op==0x1BF){
            const auto oldest=a.stack[a.stack_size-3],middle=a.stack[a.stack_size-2],factor=a.stack[a.stack_size-1];
            const auto delta=shift_right(angle_difference_q12(oldest,middle),12);
            const auto product=std::uint32_t(std::int64_t(delta)*factor);
            const auto value=signed_bits(std::uint32_t(middle)+product);
            a.stack_size-=2;replace_integer(value);
        } else if(op==0x15B){
            // 0x3FA7C: pops step (top), target, current; signed compares; below target adds step and clamps to the target,
            // above target subtracts step and clamps to the target; equal stays. Result replaces current.
            const auto current=a.stack[a.stack_size-3],target=a.stack[a.stack_size-2],step=a.stack[a.stack_size-1];
            std::int32_t value=current;
            if(current<target){
                const auto next=signed_bits(std::uint32_t(current)+std::uint32_t(step));
                value=next>=target?target:next;
            }else if(current>target){
                const auto next=signed_bits(std::uint32_t(current)-std::uint32_t(step));
                value=target<next?next:target;
            }
            a.stack_size-=2;replace_integer(value);
        } else if(op==0x157){
            const auto oldest=a.stack[a.stack_size-3],middle=a.stack[a.stack_size-2],factor=a.stack[a.stack_size-1];
            const auto delta=signed_bits(std::uint32_t(oldest)-std::uint32_t(middle));
            const auto value=signed_bits(std::uint32_t(middle)+std::uint32_t(q12_product(delta,factor)));
            a.stack_size-=2;replace_integer(value);
        } else if(op==0x158){
            const auto oldest=a.stack[a.stack_size-3],middle=a.stack[a.stack_size-2],newest=a.stack[a.stack_size-1];
            const auto value=oldest>=middle?oldest:(middle<newest?middle:newest);
            a.stack_size-=2;replace_integer(value);
        } else if (op==0xAE) replace_integer(sceneNot?0:actorNot?(notTruth?0:1):(a.stack[a.stack_size-1]==0 ? 1:0));
        else if (op==0x46) replace_integer(signed_bits(std::uint32_t{0}-static_cast<std::uint32_t>(a.stack[a.stack_size-1])));
        else if (op==0xD4) replace_integer(absolute_wrapping(a.stack[a.stack_size-1]));
        else if (op==0x173) replace_integer(static_cast<std::int32_t>(context.progress->scalars[static_cast<std::size_t>(id)])*4096);
        else if (op==0x174) {
            bool value=false; progress_bit(*context.progress,id,value); replace_integer(value ? 4096:0);
        } else if (op==0x175 || op==0x176) {
            const auto value=a.stack[a.stack_size-1];
            if (op==0x175) {
                const auto low=static_cast<std::uint8_t>(static_cast<std::uint32_t>(shift_right(value,12)));
                const auto sign=low>=128 ? static_cast<std::int32_t>(low)-256:static_cast<std::int32_t>(low);
                context.progress->scalars[static_cast<std::size_t>(id)]=static_cast<std::int8_t>(sign);
                static const bool logScalar=std::getenv("HP1_LOG_PROGRESS")!=nullptr; // r607 diagnostic only
                if(logScalar){std::printf("PROGRESS_SCALAR id=%d value=%d cursor=%u locals=%u\n",int(id),int(sign),unsigned(a.cursor),unsigned(a.local_count));std::fflush(stdout);}
            } else set_progress_bit(*context.progress,id,value!=0); //176 leaves value unshifted
            a.stack_size-=2;
        } else if (word_add) {
            const auto ref=a.stack_kind[a.stack_size-2]==ValueKind::WordArenaBufferReference?a.stack_size-2:a.stack_size-1;
            const auto integer=ref==a.stack_size-2?a.stack_size-1:a.stack_size-2;
            std::int32_t token=0;std::uint32_t origin=0;
            if(!context.word_arena.offset(context.word_arena.user,a.stack[ref],a.stack_script[ref],std::uint32_t(a.stack[integer]),token,origin)){r.status=Status::BadReference;return r;}
            --a.stack_size;a.stack[a.stack_size-1]=token;a.stack_kind[a.stack_size-1]=ValueKind::WordArenaBufferReference;a.stack_script[a.stack_size-1]=origin;r.stack_written[a.stack_size-1]=true;
        } else if(op==0x75){
            if(!context.actor_waypoint_link_backup.retreat(context.actor_waypoint_link_backup.user,a)){r.status=Status::BadReference;return r;}
        } else if(op==0xE5){
            // r607: 0x385DC pops P (top) and channel C; only when actor+BC != 0 AND C >= 0 does it send manager command 4 (group BC,
            // channel C, 0x4D7CC(P)) through 0x4CEE0(AF). A negative channel (e.g. a refused 0xD1/0xDE start) has no effect at all.
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer||a.stack_kind[a.stack_size-2]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(a.stack[a.stack_size-2]>=0){
                if(!context.sound_pitch_e5.set){r.status=Status::UnsupportedService;return r;}
                if(!context.sound_pitch_e5.set(context.sound_pitch_e5.user,a.stack[a.stack_size-2],a.stack[a.stack_size-1])){r.status=Status::BadReference;return r;}
            }
            a.stack_size-=2;
        } else if(op==0xC4){
            // r607: 0x3960C pops V (top) then K; integer operands only.
            if(a.stack_kind[a.stack_size-1]!=ValueKind::Integer||a.stack_kind[a.stack_size-2]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            if(!context.collision_c4.store(context.collision_c4.user,a,std::uint32_t(a.stack[a.stack_size-2]),std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        } else if(op==0x16F){
            if(!context.actor_waypoint_link_backup.clamp_segment(context.actor_waypoint_link_backup.user,a)){r.status=Status::BadReference;return r;}
        } else if(op==0xC9||op==0xCA){
            if(!context.actor_context_stack.change(context.actor_context_stack.user,op==0xCA)){r.status=Status::BadReference;return r;}
        } else if(op==0x163){
            if(!context.actor_waypoint_link_backup.nearest_root(context.actor_waypoint_link_backup.user,a,context.root_field1c)){r.status=Status::BadReference;return r;}
        } else if(op==0x103){
            // 3AF30: LW/ADDIU/SW at811A0+17E8 =82988 = primary+568; not Q12.
            std::uint32_t value=0;
            if(!context.save_words.read(context.save_words.user,0x568,value)||!context.save_words.store(context.save_words.user,0x568,value+1u)){r.status=Status::BadProgress;return r;}
        } else if(op==0x79){
            if(!context.actor_waypoint_link_backup.farthest(context.actor_waypoint_link_backup.user,a)){r.status=Status::BadReference;return r;}
        } else if(op==0x78){
            if(!context.actor_waypoint_link_backup.nearest(context.actor_waypoint_link_backup.user,a)){r.status=Status::BadReference;return r;}
        } else if(op==0x73){
            if(!context.actor_waypoint_link_backup.to_last(context.actor_waypoint_link_backup.user,a)){r.status=Status::BadReference;return r;}
        } else if(op==0x74){
            if(!context.actor_waypoint_link_backup.advance(context.actor_waypoint_link_backup.user,a)){r.status=Status::BadReference;return r;}
        } else if(op==0x1C2||op==0x13A){
            const std::uint32_t mask=op==0x13A?0x40000000u:0x10u;
            if(script.words[after])a.flags_a0|=mask;else a.flags_a0&=~mask;
        } else if(op==0x1A5){
            // r607: 0x4F4D0 pops vz (top), vy, vx (LHU+sign) and the template (+16 payload); 0x4E248 from the actor position.
            const auto base=a.stack_size-4;
            const auto half=[&](unsigned at){return std::int32_t(std::int16_t(std::uint16_t(std::uint32_t(a.stack[at])&0xffffu)));};
            const std::array<std::int32_t,3> vector={half(base+1),half(base+2),half(base+3)};
            if(!context.particle_emit1a4.emit_actor_vector(context.particle_emit1a4.user,a,a.stack[base],a.stack_script[base],vector)){r.status=Status::BadReference;return r;}
            a.stack_size-=4;
        } else if(op==0x7A){
            std::array<std::int32_t,3> point{};
            for(unsigned axis=0;axis<3;++axis)if(!context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,std::uint16_t(36+axis),point[axis])){r.status=Status::BadReference;return r;}
            std::array<std::int32_t,3> delta{};for(unsigned axis=0;axis<3;++axis)delta[axis]=signed_bits(std::uint32_t(point[axis])-std::uint32_t(a.position_q12[axis]));
            std::int32_t pitch=0;if(!context.motion3d.pitch(context.motion3d.user,delta,pitch)){r.status=Status::BadReference;return r;}
            const auto step=std::uint32_t(a.stack[a.stack_size-1]);const std::uint32_t current=a.rotation_words[0],wanted=0x1000000u-std::uint32_t(pitch);
            auto diff=wanted-current;
            if(signed_bits(diff)>0x7ff000)diff-=0x1000000u;
            if(signed_bits(diff)<signed_bits(0xff801000u))diff+=0x1000000u;
            const auto magnitude=signed_bits(diff)<0?0u-diff:diff;const auto amount=step<magnitude?step:magnitude;
            write_rotation_field(a,4,signed_bits((signed_bits(diff)>0?current+amount:current-amount)&0xffffffu));
            --a.stack_size;
        } else if(op==0x1A6){
            const auto base=a.stack_size-7;
            const auto half=[&](unsigned at){return std::int32_t(std::int16_t(std::uint16_t(std::uint32_t(a.stack[at])&0xffffu)));};
            const std::array<std::int32_t,3> point={a.stack[base+1],a.stack[base+2],a.stack[base+3]};
            const std::array<std::int32_t,3> vector={half(base+4),half(base+5),half(base+6)};
            if(!context.particle_emit1a4.emit_vector(context.particle_emit1a4.user,a,a.stack[base],a.stack_script[base],point,vector)){r.status=Status::BadReference;return r;}
            a.stack_size-=7;
        } else if(op==0x1A4){
            const auto base=a.stack_size-4;
            const std::array<std::int32_t,3> point={a.stack[base+1],a.stack[base+2],a.stack[base+3]};
            if(!context.particle_emit1a4.emit(context.particle_emit1a4.user,a,a.stack[base],a.stack_script[base],point)){r.status=Status::BadReference;return r;}
            a.stack_size-=4;
        } else if(op==0x1A3){
            const auto top=a.stack_size-1;
            if(!context.particle_emit1a3.emit(context.particle_emit1a3.user,a,a.stack[top],a.stack_script[top])){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if(op==0xF6){
            if(!context.actor_waypoint_link_backup.load_pose(context.actor_waypoint_link_backup.user,a)){r.status=Status::BadReference;return r;}
        } else if(op==0x160){
            // Source 0x3A608: steps = value>>12 (SRA). >0: repeat the exact one-step advance (next or +14 head);
            // 0: nothing; <0 walks previous/+18 tail, a field the typed actor state does not own: refuse by name.
            const auto steps=a.stack[a.stack_size-1]>>12;
            if(steps<0){r.status=Status::UnsupportedService;return r;}
            if(steps>65536){r.status=Status::InvalidArgument;return r;}
            for(std::int32_t step=0;step<steps;++step){
                if(!context.actor_waypoint_link_backup.advance(context.actor_waypoint_link_backup.user,a)){r.status=Status::BadReference;return r;}
            }
            --a.stack_size;
        } else if(op==0xDF||op==0xE0){
            if(!context.actor_waypoint_link_backup.copy(context.actor_waypoint_link_backup.user,a,op==0xE0)){r.status=Status::BadReference;return r;}
        } else if(op==0x1E6||op==0x1F4){
            const auto first=a.stack_size-2;
            if(!(op==0x1F4?context.actor_broadcast_event.notify_filtered:context.actor_broadcast_event.notify)(context.actor_broadcast_event.user,std::uint32_t(a.stack[first]),std::uint32_t(a.stack[first+1]))){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        } else if(op==0x1E5){
            const auto ref=a.stack_size-2;
            if(!(a.stack_kind[ref]==ValueKind::Integer?context.actor_trigger_event.notify_raw(context.actor_trigger_event.user,a.stack[ref],std::uint32_t(a.stack[ref+1]))
                :context.actor_trigger_event.notify(context.actor_trigger_event.user,a.stack[ref],a.stack_script[ref],std::uint32_t(a.stack[ref+1])))){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        } else if (op==0x1DB||op==0x1DC) {
            const auto ref=a.stack_size-2;bool applied=false;
            if(a.stack_kind[ref]==ValueKind::WaypointWordReference){
                applied=context.actor_waypoint_link_backup.or_word(context.actor_waypoint_link_backup.user,a.stack[ref],a.stack_script[ref],std::uint32_t(a.stack[a.stack_size-1]));
            }else if(a.stack_kind[ref]==ValueKind::ActorLocalReference){
                const auto apply=op==0x1DC?context.actor_local_refs.and_word:context.actor_local_refs.or_word;
                applied=apply(context.actor_local_refs.user,a,a.stack[ref],a.stack_script[ref],std::uint32_t(a.stack[a.stack_size-1]));
            }else if(a.stack_kind[ref]==ValueKind::ActorFieldWordReference&&a.stack_script[ref]==0x001c001au){
                // Self A4 (+0xA4): typed state word, mutated in place and published with the quantum.
                if(!a.field_a4_known){r.status=Status::UnsupportedActorField;return r;}
                const auto mask=std::uint32_t(a.stack[a.stack_size-1]);
                a.field_a4=op==0x1DC?(a.field_a4&mask):(a.field_a4|mask);applied=true;
            }else if(a.stack_kind[ref]==ValueKind::ActorFieldWordReference){
                const auto apply=op==0x1DC?context.actor_field_words.and_word:context.actor_field_words.or_word;
                applied=apply(context.actor_field_words.user,a.stack[ref],a.stack_script[ref],std::uint32_t(a.stack[a.stack_size-1]));
            }else{
                const auto apply=op==0x1DC?context.global_words.and_word:context.global_words.or_word;
                applied=apply(context.global_words.user,globals,a.stack[ref],a.stack_script[ref],std::uint32_t(a.stack[a.stack_size-1]));
            }
            if(!applied){r.status=Status::BadReference;return r;}a.stack_size-=2;
        } else if (op==0x1C9) {
            const auto at=a.stack_size-2;std::int32_t value=0;
            std::uint32_t raw=0;
            if((a.stack_kind[at]==ValueKind::Integer&&a.stack_script[at])||(a.stack_kind[at]==ValueKind::SceneReference&&!encodeScene(a.stack[at],a.stack_script[at],raw))||
                !context.word_arena.find_value(context.word_arena.user,a.stack[at+1],a.stack_script[at+1],a.stack[at],a.stack_kind[at],a.stack_script[at],value)){r.status=Status::BadReference;return r;}
            a.stack[at]=value;a.stack_kind[at]=ValueKind::Integer;a.stack_script[at]=0;r.stack_written[at]=true;--a.stack_size;
        } else if (op==0x1AF) {
            const auto at=a.stack_size-1;std::int32_t value=0;ValueKind kind=ValueKind::Integer;std::uint32_t origin=0;
            if(!context.word_arena.read_value(context.word_arena.user,a.stack[at],a.stack_script[at],value,kind,origin)){r.status=Status::BadReference;return r;}
            std::uint32_t raw=0;if((kind!=ValueKind::Integer&&kind!=ValueKind::SceneReference&&kind!=ValueKind::ActorReference)||(kind==ValueKind::Integer&&origin)||(kind==ValueKind::ActorReference&&origin!=129)|| // r607 item 176
(kind==ValueKind::SceneReference&&!encodeScene(value,origin,raw))){r.status=Status::BadReference;return r;}
            a.stack[at]=value;a.stack_kind[at]=kind;a.stack_script[at]=origin;r.stack_written[at]=true;
        } else if (op==0x1B0) {
            const auto ref=a.stack_size-2;
            const auto at=a.stack_size-1;
            const bool stored=context.word_arena.store_value?context.word_arena.store_value(context.word_arena.user,a.stack[ref],a.stack_script[ref],a.stack[at],a.stack_kind[at],a.stack_script[at]):context.word_arena.store(context.word_arena.user,a.stack[ref],a.stack_script[ref],std::uint32_t(a.stack[at]));
            if(!stored){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        } else if (op==0x1E2) {
            const auto src=a.stack_size-3,dst=a.stack_size-2;
            const auto words=shift_right(a.stack[a.stack_size-1],12); // Original SRA, not1AD SRL.
            if(!context.word_arena.copy(context.word_arena.user,a.stack[src],a.stack_script[src],a.stack[dst],a.stack_script[dst],words)){r.status=Status::BadReference;return r;}
            a.stack_size-=3;
        } else if (op==0x1FA) {
            if(((std::uint32_t(a.stack[a.stack_size-2])>>12)-1u)>=7u){r.status=Status::InvalidArgument;return r;}
            if(!context.scene_texture_relative.store){r.status=Status::MissingService;return r;}
            if(!context.scene_texture_relative.store(context.scene_texture_relative.user,
                std::uint32_t(a.stack[a.stack_size-2]),std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            a.stack_size-=2;
        } else if(op>=0x5D&&op<=0x62){
            // 0x3C074 (0,0,v), 0x3C0B4 (0,0,-v), 0x3C24C (v,0,0), 0x3C28C (-v,0,0), r607: 0x3C4B4 (0,v,0), 0x3C51C (0,-v,0): the popped vector
            // is rotated by the actor's own angles and added to its position (0x3BFF0). Oracle: r607-ops-check.
            const auto popped=a.stack[a.stack_size-1];const auto negated=signed_bits(std::uint32_t{0}-std::uint32_t(popped));
            const std::array<std::int32_t,3> vector=op==0x5D?std::array<std::int32_t,3>{{0,popped,0}}:op==0x5E?std::array<std::int32_t,3>{{0,negated,0}}:
                op==0x5F?std::array<std::int32_t,3>{{0,0,popped}}:op==0x60?std::array<std::int32_t,3>{{0,0,negated}}:op==0x61?std::array<std::int32_t,3>{{popped,0,0}}:std::array<std::int32_t,3>{{negated,0,0}};
            if(!context.motion3d.move(context.motion3d.user,a,vector)){r.status=Status::UnsupportedActorField;return r;}
            --a.stack_size;
        } else if(op>=0x63&&op<=0x68){
            // 0x3EE84/0x3EEB0 (+0x28), 0x39A20/0x39A4C (+0x2C), 0x3EEDC/0x3EF08 (+0x24): word = (word -/+ popped) & 0xFFFFFF.
            const unsigned field=(op==0x63||op==0x64)?5u:(op==0x65||op==0x66)?6u:4u;
            const bool subtract=op==0x63||op==0x65||op==0x68;
            std::int32_t old=0;if(!read_rotation_field(a,std::uint16_t(field),old)){r.status=Status::UnsupportedActorField;return r;}
            const auto amount=std::uint32_t(a.stack[a.stack_size-1]);
            const auto value=(subtract?std::uint32_t(old)-amount:std::uint32_t(old)+amount)&0xffffffu;
            write_rotation_field(a,std::uint16_t(field),signed_bits(value));--a.stack_size;
        } else if(op==0x153){
            // r607: 0x3FD0C: pop step (top) and an actor; like 0x6A but toward the POPPED actor (4547C(other+0x34, actor+0x34)).
            std::int32_t otherX=0,otherZ=0,atan=0;
            if(!context.actor_refs.position_xz(context.actor_refs.user,a,a.stack[a.stack_size-2],a.stack_script[a.stack_size-2],otherX,otherZ)){r.status=Status::BadReference;return r;}
            const auto deltaX=signed_bits(std::uint32_t(otherX)-std::uint32_t(a.position_q12[0]));
            const auto deltaZ=signed_bits(std::uint32_t(otherZ)-std::uint32_t(a.position_q12[2]));
            if(!context.angle138.read(context.angle138.user,deltaX,deltaZ,atan)){r.status=Status::BadReference;return r;}
            const std::uint32_t current=a.rotation_words[1],wanted=(std::uint32_t(atan)&4095u)<<12,step=std::uint32_t(a.stack[a.stack_size-1]);
            auto delta=wanted-current;
            if(signed_bits(delta)>0x7ff000)delta-=0x1000000u;
            if(signed_bits(delta)<signed_bits(0xff801000u))delta+=0x1000000u;
            const auto magnitude=signed_bits(delta)<0?0u-delta:delta;
            const auto amount=step<magnitude?step:magnitude;
            write_rotation_field(a,5,signed_bits((signed_bits(delta)>0?current+amount:current-amount)&0xffffffu));
            a.stack_size-=2;
        } else if(op==0x6A||op==0xC1){
            // C1/3A50C uses the opposite step sign with the same original delta and clamp.
            // 0x3A3AC: like 0x6D toward the ROOT actor's +0x34/+0x3C (4547C(root+0x34, actor+0x34)); pops only the step.
            std::int32_t rootX=0,rootZ=0,atan=0;
            if(!context.root_field1c.read(context.root_field1c.user,1,a,rootX)||!context.root_field1c.read(context.root_field1c.user,3,a,rootZ)){r.status=Status::BadReference;return r;}
            const auto deltaX=signed_bits(std::uint32_t(rootX)-std::uint32_t(a.position_q12[0]));
            const auto deltaZ=signed_bits(std::uint32_t(rootZ)-std::uint32_t(a.position_q12[2]));
            if(!context.angle138.read(context.angle138.user,deltaX,deltaZ,atan)){r.status=Status::BadReference;return r;}
            const std::uint32_t current=a.rotation_words[1],wanted=(std::uint32_t(atan)&4095u)<<12,step=std::uint32_t(a.stack[a.stack_size-1]);
            auto delta=wanted-current;
            if(signed_bits(delta)>0x7ff000)delta-=0x1000000u;
            if(signed_bits(delta)<signed_bits(0xff801000u))delta+=0x1000000u;
            const auto magnitude=signed_bits(delta)<0?0u-delta:delta;
            const auto amount=step<magnitude?step:magnitude;
            write_rotation_field(a,5,signed_bits((((signed_bits(delta)>0) != (op==0xC1))?current+amount:current-amount)&0xffffffu));
            --a.stack_size;
        } else if(op==0x6E||op==0x6B){
            // r607: 0x39D20: pop step (top) then the point (x,y,z); 0x45548 gives the 4547C yaw AND the 454CC pitch from the SAME pose,
            // then the yaw (+0x28) turns toward yaw and the pitch (+0x24) toward 0x1000000 - pitch, each by at most `step` (0x6D then 0x6C).
            // 0x6B (0x3A258) takes the point from the ROOT actor's position and pops only the step.
            const auto n=a.stack_size;
            std::array<std::int32_t,3> point{};
            if(op==0x6B){for(unsigned axis=0;axis<3;++axis)if(!context.root_field1c.read(context.root_field1c.user,std::int32_t(axis+1),a,point[axis])){r.status=Status::BadReference;return r;}}
            else point={a.stack[n-4],a.stack[n-3],a.stack[n-2]};
            const auto deltaX=signed_bits(std::uint32_t(point[0])-std::uint32_t(a.position_q12[0]));
            const auto deltaY=signed_bits(std::uint32_t(point[1])-std::uint32_t(a.position_q12[1]));
            const auto deltaZ=signed_bits(std::uint32_t(point[2])-std::uint32_t(a.position_q12[2]));
            const auto step=std::uint32_t(a.stack[n-1]);
            std::int32_t atan=0,pitch=0;
            if(!context.angle138.read(context.angle138.user,deltaX,deltaZ,atan)||!context.motion3d.pitch(context.motion3d.user,{{deltaX,deltaY,deltaZ}},pitch)){r.status=Status::BadReference;return r;}
            const auto turn=[&](std::uint32_t current,std::uint32_t wanted){
                auto delta=wanted-current;
                if(signed_bits(delta)>0x7ff000)delta-=0x1000000u;
                if(signed_bits(delta)<signed_bits(0xff801000u))delta+=0x1000000u;
                const auto magnitude=signed_bits(delta)<0?0u-delta:delta;
                const auto amount=step<magnitude?step:magnitude;
                return signed_bits((signed_bits(delta)>0?current+amount:current-amount)&0xffffffu);
            };
            const auto yaw=turn(a.rotation_words[1],(std::uint32_t(atan)&4095u)<<12);
            const auto pitchValue=turn(a.rotation_words[0],0x1000000u-std::uint32_t(pitch));
            write_rotation_field(a,5,yaw);write_rotation_field(a,4,pitchValue);
            a.stack_size-=op==0x6B?1:4;
        } else if(op==0x69){
            std::array<std::int32_t,3> point{};
            for(unsigned axis=0;axis<3;++axis)if(!context.root_field1c.read(context.root_field1c.user,std::int32_t(axis+1),a,point[axis])){r.status=Status::BadReference;return r;}
            std::int32_t pitch=0;
            if(!context.motion3d.pitch(context.motion3d.user,{{signed_bits(std::uint32_t(point[0])-std::uint32_t(a.position_q12[0])),
                signed_bits(std::uint32_t(point[1])-std::uint32_t(a.position_q12[1])),signed_bits(std::uint32_t(point[2])-std::uint32_t(a.position_q12[2]))}},pitch)){r.status=Status::BadReference;return r;}
            const std::uint32_t current=a.rotation_words[0],step=std::uint32_t(a.stack[a.stack_size-1]);
            auto delta=0x1000000u-std::uint32_t(pitch)-current;
            if(signed_bits(delta)>0x7ff000)delta-=0x1000000u;
            if(signed_bits(delta)<signed_bits(0xff801000u))delta+=0x1000000u;
            const auto magnitude=signed_bits(delta)<0?0u-delta:delta;
            const auto amount=step<magnitude?step:magnitude;
            write_rotation_field(a,4,signed_bits((signed_bits(delta)>0?current+amount:current-amount)&0xffffffu));
            --a.stack_size;
        } else if(op==0x6C||op==0x6D){
            // 0x39B14 / 0x39C1C: pop step (top), then the point (x,y,z); turn the pitch (+0x24, via 454CC/5FAB8 pitch) or the yaw (+0x28, via
            // 4547C atan2 of the XZ delta) toward it by at most `step`, wrapping like 0x7B/0x7C.
            const auto n=a.stack_size;
            const std::array<std::int32_t,3> point{{a.stack[n-4],a.stack[n-3],a.stack[n-2]}};
            const auto deltaX=signed_bits(std::uint32_t(point[0])-std::uint32_t(a.position_q12[0]));
            const auto deltaY=signed_bits(std::uint32_t(point[1])-std::uint32_t(a.position_q12[1]));
            const auto deltaZ=signed_bits(std::uint32_t(point[2])-std::uint32_t(a.position_q12[2]));
            const auto step=std::uint32_t(a.stack[n-1]);
            std::uint32_t current=0,wanted=0;unsigned field=5;
            if(op==0x6D){
                std::int32_t atan=0;
                if(!context.angle138.read(context.angle138.user,deltaX,deltaZ,atan)){r.status=Status::BadReference;return r;}
                current=a.rotation_words[1];wanted=(std::uint32_t(atan)&4095u)<<12;field=5;
            }else{
                std::int32_t pitch=0;
                if(!context.motion3d.pitch(context.motion3d.user,{{deltaX,deltaY,deltaZ}},pitch)){r.status=Status::BadReference;return r;}
                current=a.rotation_words[0];wanted=0x1000000u-std::uint32_t(pitch);field=4;
            }
            auto delta=wanted-current;
            if(signed_bits(delta)>0x7ff000)delta-=0x1000000u;
            if(signed_bits(delta)<signed_bits(0xff801000u))delta+=0x1000000u;
            const auto magnitude=signed_bits(delta)<0?0u-delta:delta;
            const auto amount=step<magnitude?step:magnitude;
            const auto value=(signed_bits(delta)>0?current+amount:current-amount)&0xffffffu;
            write_rotation_field(a,std::uint16_t(field),signed_bits(value));
            a.stack_size-=4;
        } else if((op==0x7B||op==0x7C)){
            // 7B/3A0C0 turns yaw via4547C. 7C/39EAC also turns pitch via45548;
            // both use the same popped unsigned maximum step, wrapping and mask.
            if(!context.angle138.read||!context.actor_waypoint_link_backup.read){r.status=Status::MissingService;return r;}
            for(unsigned b=0;b<4;++b)if(a.rotation_known[4+b]!=1){r.status=Status::UnsupportedActorField;return r;}
            std::int32_t waypointX=0,waypointZ=0,atan=0;
            if(!context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,36,waypointX)||
               !context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,38,waypointZ)){r.status=Status::BadReference;return r;}
            const auto deltaX=signed_bits(std::uint32_t(waypointX)-std::uint32_t(a.position_q12[0]));
            const auto deltaZ=signed_bits(std::uint32_t(waypointZ)-std::uint32_t(a.position_q12[2]));
            if(!context.angle138.read(context.angle138.user,deltaX,deltaZ,atan)){r.status=Status::BadReference;return r;}
            std::int32_t pitch=0;
            if(op==0x7C){
                if(!context.motion3d.pitch){r.status=Status::MissingService;return r;}
                for(unsigned byte=0;byte<4;++byte)if(a.rotation_known[byte]!=1){r.status=Status::UnsupportedActorField;return r;}
                std::int32_t waypointY=0;
                if(!context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,37,waypointY)||
                   !context.motion3d.pitch(context.motion3d.user,{{deltaX,signed_bits(std::uint32_t(waypointY)-std::uint32_t(a.position_q12[1])),deltaZ}},pitch)){r.status=Status::BadReference;return r;}
            }
            const auto current=a.rotation_words[1],target=(std::uint32_t(atan)&4095u)<<12,step=std::uint32_t(a.stack[a.stack_size-1]);
            auto delta=target-current;
            if(signed_bits(delta)>0x7ff000)delta-=0x1000000u;
            if(signed_bits(delta)<signed_bits(0xff801000u))delta+=0x1000000u;
            const auto magnitude=signed_bits(delta)<0?0u-delta:delta;
            const auto amount=step<magnitude?step:magnitude;
            const auto value=(signed_bits(delta)>0?current+amount:current-amount)&0xffffffu;
            write_rotation_field(a,5,signed_bits(value));
            if(op==0x7C){
                const auto old=a.rotation_words[0],wanted=0x1000000u-std::uint32_t(pitch);
                auto change=wanted-old;
                if(signed_bits(change)>0x7ff000)change-=0x1000000u;
                if(signed_bits(change)<signed_bits(0xff801000u))change+=0x1000000u;
                const auto distance=signed_bits(change)<0?0u-change:change;
                const auto amountPitch=step<distance?step:distance;
                write_rotation_field(a,4,signed_bits((signed_bits(change)>0?old+amountPitch:old-amountPitch)&0xffffffu));
            }
            --a.stack_size;
        } else if(op==0x15F){
            // 0x3FB80: stack (deep -> top) X, Z, x0, z0, x1, z1 -> 1 when x0<=X<=x1 and z0<=Z<=z1 (signed), else 0; five slots popped.
            const auto at=a.stack_size;
            const auto pointX=a.stack[at-6],pointZ=a.stack[at-5],lowX=a.stack[at-4],lowZ=a.stack[at-3],highX=a.stack[at-2],highZ=a.stack[at-1];
            std::int32_t inside=0;
            if(pointX>=lowX&&highX>=pointX&&pointZ>=lowZ){inside=highZ>=pointZ?1:0;}
            a.stack_size-=5;replace_integer(inside);
        } else if(op==0x15D){
            for(unsigned b=0;b<4;++b)if(a.rotation_known[4+b]!=1){r.status=Status::UnsupportedActorField;return r;}
            const auto current=a.rotation_words[1],target=std::uint32_t(a.stack[a.stack_size-2]),step=std::uint32_t(a.stack[a.stack_size-1]);
            auto delta=target-current;
            if(signed_bits(delta)>0x7ff000)delta-=0x1000000u;
            if(signed_bits(delta)<signed_bits(0xff801000u))delta+=0x1000000u;
            const auto magnitude=signed_bits(delta)<0?0u-delta:delta;
            const auto amount=step<magnitude?step:magnitude;
            const auto value=(signed_bits(delta)>0?current+amount:current-amount)&0xffffffu;
            write_rotation_field(a,5,signed_bits(value));a.stack_size-=2;
        } else if(op==0x138){
            if(!context.angle138.read){r.status=Status::MissingService;return r;}
            std::int32_t value=0;
            if(!context.angle138.read(context.angle138.user,a.stack[a.stack_size-2],a.stack[a.stack_size-1],value)){r.status=Status::BadReference;return r;}
            --a.stack_size;replace_integer(signed_bits((std::uint32_t(value)&4095u)<<12));
        } else if(op==0xC5){
            if(!context.point_c5.apply(context.point_c5.user,a,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if(op==0x15A){
            //3B2B8 ->45424: pop targetZ,targetX,source SUBU/SRA6/IR16/SQR
            //and wrapped sum. Y is zero; unlike12C there is NO square root.
            const auto value=squared_distance_q12({a.position_q12[0],0,a.position_q12[2]},{a.stack[a.stack_size-2],0,a.stack[a.stack_size-1]});
            --a.stack_size;replace_integer(value);
        } else if(op==0x177){
            if(!context.distance12c.square_root){r.status=Status::MissingService;return r;}
            std::int32_t value=0;
            if(!context.distance12c.square_root(context.distance12c.user,std::uint32_t(a.stack[a.stack_size-1]),value)){r.status=Status::BadReference;return r;}
            replace_integer(value);
        } else if(op==0x159){
            // r607: 0x3B22C -> 0x4534C: pop z (top), y, x; push the wrapped sum of truncated ((position-point)>>6)^2, no square root.
            for(unsigned i=0;i<3;++i)if(a.stack_kind[a.stack_size-1-i]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            const auto sum=squared_distance_q12(a.position_q12,{a.stack[a.stack_size-3],a.stack[a.stack_size-2],a.stack[a.stack_size-1]});
            a.stack_size-=2;replace_integer(sum);
        } else if(op==0x10A){
            // 0x3B130 -> 0x452CC: pop z (top), y, x; value = sqrt(sum of ((position-point)>>6)^2) via 5FD58 squares and the 5DA54 root.
            if(!context.distance12c.square_root){r.status=Status::MissingService;return r;}
            for(unsigned i=0;i<3;++i)if(a.stack_kind[a.stack_size-1-i]!=ValueKind::Integer){r.status=Status::BadReference;return r;}
            const auto sum=squared_distance_q12(a.position_q12,{a.stack[a.stack_size-3],a.stack[a.stack_size-2],a.stack[a.stack_size-1]});
            std::int32_t value=0;
            if(!context.distance12c.square_root(context.distance12c.user,std::uint32_t(sum),value)){r.status=Status::BadReference;return r;}
            a.stack_size-=2;replace_integer(value);
        } else if(op==0x12C){
            if(!context.distance12c.read){r.status=Status::MissingService;return r;}
            std::int32_t value=0;
            if(!context.distance12c.read(context.distance12c.user,a,a.stack[a.stack_size-2],a.stack[a.stack_size-1],value)){r.status=Status::BadReference;return r;}
            --a.stack_size;replace_integer(value);
        } else if(op==0x1DD||op==0x1DE){
            const auto input=a.stack[a.stack_size-1];std::int32_t angle=0;
            const auto read=[&](std::uint32_t index,std::int32_t& sample){return context.source_trigonometry.read(context.source_trigonometry.user,signed_bits(index<<12),false,sample);};
            if(op==0x1DD){
                bool found=false;
                if(!hp1native::inverse_original_sine41918(input,read,found,angle)){r.status=Status::BadReference;return r;}
                if(found)replace_integer(angle);else --a.stack_size;
            }else{
                if(!hp1native::quantize_original_sine45ed8(input,read,angle)){r.status=Status::BadReference;return r;}
                replace_integer(signed_bits(std::uint32_t(angle)<<12));
            }
        } else if(op==0x1CB||op==0x1CC||op==0x1CD){
            const auto negativePitch=signed_bits(0u-a.rotation_words[0]);std::int32_t pitch=0,horizontal=0;
            if(op!=0x1CC&&!context.source_trigonometry.read(context.source_trigonometry.user,signed_bits(a.rotation_words[1]),op==0x1CD,horizontal)){r.status=Status::BadReference;return r;}
            if(!context.source_trigonometry.read(context.source_trigonometry.user,negativePitch,op!=0x1CC,pitch)){r.status=Status::BadReference;return r;}
            if(op==0x1CC)push(pitch);
            else{
                // Source MULT/MFLO/SRA12, without floating point or signed-overflow UB.
                const auto product=signed_bits(std::uint32_t(std::int64_t(horizontal)*pitch));
                push(shift_right(product,12));
            }
        } else if(op==0xAC||op==0xAD){
            std::int32_t value=0;if(!context.source_trigonometry.read(context.source_trigonometry.user,a.stack[a.stack_size-1],op==0xAD,value)){r.status=Status::BadReference;return r;}replace_integer(value);
        } else if(op==0x161){
            std::int32_t value=0;if(!context.actor_waypoint_link_backup.rectangle(context.actor_waypoint_link_backup.user,a,a.stack[a.stack_size-2],a.stack[a.stack_size-1],value)){r.status=Status::BadReference;return r;}--a.stack_size;replace_integer(value);
        } else if(op==0x1BB){
            // 0x3A85C: same rectangle test as 0x161 (current waypoint +0x10/+0x18 against its link or actor+0x14), but the point is the
            // ROOT78A1C actor's X/Z (+0x34/+0x3C, selectors 1/3 of the root field reader); the result is pushed, nothing popped.
            std::int32_t x=0,z=0,value=0;
            if(!context.root_field1c.read(context.root_field1c.user,1,a,x)||!context.root_field1c.read(context.root_field1c.user,3,a,z)||
               !context.actor_waypoint_link_backup.rectangle(context.actor_waypoint_link_backup.user,a,x,z,value)){r.status=Status::BadReference;return r;}
            push(value);
        } else if(op==0x15C){
            // 0x3FAF8: pops four words; (top - third)^2 + (second - deepest)^2, each square = MULT low>>12 | high<<20 (Q12), 32-bit wrap sum.
            const auto at=a.stack_size;
            const auto q12square=[](std::uint32_t delta){
                const auto product=std::int64_t(std::int32_t(delta))*std::int64_t(std::int32_t(delta));
                const auto low=std::uint32_t(std::uint64_t(product)&0xffffffffull),high=std::uint32_t(std::uint64_t(product)>>32);
                return std::uint32_t((low>>12)|(high<<20));
            };
            const auto first=std::uint32_t(a.stack[at-1])-std::uint32_t(a.stack[at-3]);
            const auto second=std::uint32_t(a.stack[at-2])-std::uint32_t(a.stack[at-4]);
            a.stack_size-=3;replace_integer(signed_bits(q12square(second)+q12square(first)));
        } else if(op==0x164){
            if(!context.particle_release164.release(context.particle_release164.user,a)){r.status=Status::BadReference;return r;}
        } else if(op==0xBE){
            if(!context.lives_be.step(context.lives_be.user)){r.status=Status::BadProgress;return r;}
        } else if(op==0x1D8){
            if(!context.animation_clear1d8.clear(context.animation_clear1d8.user,a)){r.status=Status::BadReference;return r;}
        } else if(op==0x1D1){
            if(!context.animation_clear1d1.clear(context.animation_clear1d1.user,a)){r.status=Status::BadReference;return r;}
        } else if(op==0x11D){
            // 0x3BC30: top -> +0x15A, second -> +0x159, third -> +0x158, then +0x15B := 1; each value is shifted right 12 (logical) and truncated to a byte.
            const auto at=a.stack_size;
            const auto byteOf=[](std::int32_t v){return std::uint8_t((std::uint32_t(v)>>12)&0xffu);};
            if(!context.byte_clear11e.set3(context.byte_clear11e.user,a,byteOf(a.stack[at-3]),byteOf(a.stack[at-2]),byteOf(a.stack[at-1]))){r.status=Status::BadReference;return r;}
            a.stack_size-=3;
        } else if(op==0x11E){
            if(!context.byte_clear11e.clear(context.byte_clear11e.user,a)){r.status=Status::BadReference;return r;}
        } else if(op==0x1FC){
            // 0x42270: top = raw target descriptor index, second = start face (Q12). Nothing is pushed.
            if(!context.texture_remap1fc.remap(context.texture_remap1fc.user,a,std::uint32_t(a.stack[a.stack_size-2]),std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        } else if(op==0x81){
            // 0x3BAA0: +A0 &= ~0x42C, then 1->|8, 2->|0x400, 3->|0x20, 4->nothing; any other value ORs 4 AND stores 1 into the progress
            // dirty word 0x7BA68 (r607: owned by the progress image, ProgressDirtyService).
            const auto mode=a.stack[a.stack_size-1];
            if((mode<1||mode>4)&&!context.progress_dirty.mark){r.status=Status::MissingService;return r;}
            if((mode<1||mode>4)&&!context.progress_dirty.mark(context.progress_dirty.user)){r.status=Status::BadProgress;return r;}
            auto bits=std::uint32_t(a.flags_a0)&~0x42cu;
            if(mode==1)bits|=8u;else if(mode==2)bits|=0x400u;else if(mode==3)bits|=0x20u;else if(mode!=4)bits|=4u;
            a.flags_a0=bits;--a.stack_size;
        } else if(op==0x1E3){
            // 0x3A8F8: the 0x1F5 search with (x,z) = the ROOT actor's +0x34/+0x3C (root_field1c selectors 1 and 3); pushes 4096 / 0.
            std::int32_t x=0,z=0,value=0;
            if(!context.root_field1c.read(context.root_field1c.user,1,a,x)||!context.root_field1c.read(context.root_field1c.user,3,a,z)){r.status=Status::BadReference;return r;}
            if(!context.actor_waypoint_link_backup.search_rectangle(context.actor_waypoint_link_backup.user,a,x,z,value)){r.status=Status::BadReference;return r;}
            push(value);
        } else if(op==0x1F5){
            // 0x3A81C pops z (top) then x, searches the waypoint rectangles (3A6A4) and pushes 4096 / 0.
            std::int32_t value=0;
            if(!context.actor_waypoint_link_backup.search_rectangle(context.actor_waypoint_link_backup.user,a,a.stack[a.stack_size-2],a.stack[a.stack_size-1],value)){r.status=Status::BadReference;return r;}
            --a.stack_size;replace_integer(value);
        } else if(op==0x205){
            std::int32_t value=0;if(!context.actor_waypoint_link_backup.clamp_rectangle(context.actor_waypoint_link_backup.user,a,a.stack[a.stack_size-1],value)){r.status=Status::BadReference;return r;}replace_integer(value);
        } else if(op==0x117){
            replace_integer(signed_bits(~std::uint32_t(a.stack[a.stack_size-1])));
        } else if(op==0xFB||op==0xFC){
            const auto height=std::uint32_t(a.position_q12[1]),amount=std::uint32_t(a.stack[a.stack_size-1]);
            a.position_q12[1]=signed_bits(op==0xFB?height+amount:height-amount);
            --a.stack_size;
        } else if(op==0xDB||op==0xDC||op==0x115||op==0x116){
            const auto raw=std::uint32_t(a.stack[a.stack_size-1]);
            const auto amount=signed_bits((op==0xDC||op==0x116)?0u-raw:raw);
            const auto dx=q12_product(amount,facingX),dz=q12_product(amount,facingZ);
            a.position_q12[0]=signed_bits(std::uint32_t(a.position_q12[0])+std::uint32_t(dx));
            a.position_q12[2]=signed_bits(std::uint32_t(a.position_q12[2])+std::uint32_t(dz));
            --a.stack_size;
        } else if(op==0x1D4){
            if(!context.animation_mask.write(context.animation_mask.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            --a.stack_size;++r.animation_mask_count;
        } else if(op==0xFF||op==0x59||op==0x5A||(op>=0x55&&op<=0x58)){
            if(!context.physical_words.store(context.physical_words.user,std::uint16_t(op),std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if(op==0x1D5||op==0x1CE){
            // A literal NULL only pops; it does not ensure or read a context (41540 / r607: 4117C both test the popped word first).
            if(a.stack_kind[a.stack_size-1]==ValueKind::SceneReference&&
               !(op==0x1CE?context.secondary_animation.start_primary:context.secondary_animation.start)(context.secondary_animation.user,a,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if(op==0x1D6||op==0x1D9||op==0x1D2){
            const auto fn=op==0x1D6?context.secondary_animation.seek:op==0x1D2?context.secondary_animation.rate_primary:context.secondary_animation.rate;
            if(!fn(context.secondary_animation.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if(op==0x1D7){
            a.flags&=~std::uint32_t{0x10000};
        } else if(op==0x1D0){ // r607 item 101: 0x41334, primary twin of 0x1D7 (9C &= ~0x4000, the bit 0x1CE sets)
            a.flags&=~std::uint32_t{0x4000};
        } else if(op==0x166){
            if(!context.base_animation7d.seek166(context.base_animation7d.user,a,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if(op==0x52){
            if(!context.base_animation7d.seek_frame52(context.base_animation7d.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if(op==0x7E){
            a.flags&=~std::uint32_t{8};
        } else if(op==0x1ED){
            if(!context.base_animation7d.transition1ed(context.base_animation7d.user,a,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if(op==0x7D){
            if(!context.base_animation7d.bind(context.base_animation7d.user,a,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if(op==0xC3){
            if(!context.process_budget.timer_c3(context.process_budget.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            --a.stack_size;
        } else if(op==0x97){ // r607 item 101: 0x385C8 drops two words, nothing else
            a.stack_size-=2;
        } else if(op==0xD8){ // r607 item 101: 0x55EFC top := 0x1000 / -0x1000 / 0 by sign, in place
            auto& top=a.stack[a.stack_size-1];top=top>0?4096:top<0?-4096:0;a.stack_kind[a.stack_size-1]=ValueKind::Integer;
        } else if(op==0xC2){
            const auto first=std::uint32_t(shift_right(a.stack[a.stack_size-2],12));
            const auto second=std::uint32_t(shift_right(a.stack[a.stack_size-1],12));
            if(!context.process_budget.set_effect_words_c2(context.process_budget.user,first,second)){r.status=Status::BadProgress;return r;}
            a.stack_size-=2;
        } else if(op==0x1F9){
            const auto base=a.stack_size-2;std::int32_t value=0;
            if(!context.trigger_presence1f9.read(context.trigger_presence1f9.user,a,a.stack[base],a.stack_script[base],std::uint32_t(a.stack[base+1]),value)||
               (value!=0&&value!=4096)){r.status=Status::BadReference;return r;}
            --a.stack_size;replace_integer(value);
        } else if(op==0x1F6){
            // Whole41F20..41F7C: signed DIV/MFHI of the two RAW stack
            // integers. No Q12 rescale, following operand, random draw or
            // service. BREAK guards refuse atomically in the native caller.
            const auto left=a.stack[a.stack_size-2],right=a.stack[a.stack_size-1];
            if(!right||(left==std::numeric_limits<std::int32_t>::min()&&right==-1)){
                r.status=Status::ArithmeticTrap;return r;
            }
            const auto remainder=std::int32_t(std::int64_t(left)%std::int64_t(right));
            --a.stack_size;replace_integer(remainder);
        } else if(op==0x1FB){
            // Source3B458: unsigned integer parts, no draw for counts0/1/2.
            // >=3 chooses a different index with ONE shared draw and at most
            // ONE subtraction; do not normalize malformed indices with modulo.
            auto index=std::uint32_t(a.stack[a.stack_size-2])>>12;
            const auto count=std::uint32_t(a.stack[a.stack_size-1])>>12;
            if(count==2)index=1u-index;
            else if(count>=3){
                const auto draw=context.random.draw(context.random.owner);++r.random_draw_count;
                index+=1u+draw%(count-1u);if(index>=count)index-=count;
            }
            --a.stack_size;replace_integer(signed_bits(index<<12));
        } else if (actorIdentityOr) {
            const auto at=a.stack_kind[a.stack_size-2]==ValueKind::ActorReference?a.stack_size-2:a.stack_size-1;
            const auto token=a.stack[at];const auto origin=a.stack_script[at];--a.stack_size;
            a.stack[a.stack_size-1]=token;a.stack_kind[a.stack_size-1]=ValueKind::ActorReference;a.stack_script[a.stack_size-1]=origin;
        } else if (scalar_binary_operation(op)) {
            const auto right=a.stack[a.stack_size-1], left=a.stack[a.stack_size-2];
            std::int32_t value=0;
            if (op==0x49) value=signed_bits(static_cast<std::uint32_t>(left)+static_cast<std::uint32_t>(right));
            if (op==0x4A) value=signed_bits(static_cast<std::uint32_t>(left)-static_cast<std::uint32_t>(right));
            if (op==0x4B) value=q12_product(left,right);
            if (op==0x4C){
                const auto numerator=signed_bits(std::uint32_t(left)<<8);
                if(right==0||(numerator==std::numeric_limits<std::int32_t>::min()&&right==-1)){r.status=Status::ArithmeticTrap;return r;}
                const auto quotient=std::int64_t(numerator)/std::int64_t(right);value=signed_bits(std::uint32_t(quotient)<<4);
            }
            if (op==0x4E) value=left==right ? 1:0;
            if(sceneEquality){std::uint32_t lhs=std::uint32_t(left),rhs=std::uint32_t(right);const auto n=a.stack_size;
                if(a.stack_kind[n-2]==ValueKind::SceneReference&&!encodeScene(left,a.stack_script[n-2],lhs)){r.status=Status::BadReference;return r;}
                if(a.stack_kind[n-1]==ValueKind::SceneReference&&!encodeScene(right,a.stack_script[n-1],rhs)){r.status=Status::BadReference;return r;}
                value=(op==0x4E?lhs==rhs:lhs!=rhs)?1:0;}
            if(actorEquality)value=(op==0x4E?actorEqualValue:!actorEqualValue)?1:0;
            if(bufferEquality)value=op==0x4E?0:1; // item 168
            if (op==0x4F) value=left<right ? 1:0;
            if (op==0x53) value=left>right ? 1:0;
            if (op==0xB5) value=(actorAnd?(andTruth[0]&&andTruth[1]):(left!=0&&right!=0))?1:0;
            if (op==0xB6) value=actorTruthOr?(actorTruthOrValue?1:0):signed_bits(static_cast<std::uint32_t>(left)|static_cast<std::uint32_t>(right));
            if (op==0xB7) value=signed_bits(static_cast<std::uint32_t>(left)&static_cast<std::uint32_t>(right));
            if (op==0xBA&&!sceneEquality&&!actorEquality&&!bufferEquality) value=left!=right ? 1:0;
            if (op==0xD7) value=left<right ? right:left;
            if (op==0xD6) value=right<left ? right:left; // 0x37FF4: blt top,second -> top else second (pair of 0xD7)
            if (op==0xBB) value=left>=right ? 1:0;
            if (op==0xBC) value=left<=right ? 1:0;
            if (op==0x14D) value=angle_difference_q12(left,right);
            if(counterEquality)value=(op==0x4E?counterEqualValue:!counterEqualValue)?1:0;
            --a.stack_size; replace_integer(value);
        } else if(op==0x147){
            const auto n=a.stack_size;std::int32_t token=0;
            if(!context.counter_effects.allocate(context.counter_effects.user,a,std::uint32_t(a.stack[n-1]),std::uint32_t(a.stack[n-2]),token)||token<0||token>4){r.status=Status::BadReference;return r;}
            a.stack_size-=2;push(token,token?ValueKind::CounterEffectReference:ValueKind::Integer,token?counter_reference_origin:0);
        } else if(op==0x148||op==0x149){
            const auto at=a.stack_size-needed;
            if(a.stack_kind[at]==ValueKind::CounterEffectReference){
                const bool accepted=op==0x148?context.counter_effects.append(context.counter_effects.user,a,a.stack[at],std::uint32_t(a.stack[at+2]),std::uint32_t(a.stack[at+1])):context.counter_effects.stop(context.counter_effects.user,a.stack[at]);
                if(!accepted){r.status=Status::BadReference;return r;}}
            a.stack_size-=needed;
        } else if (op==0x05) {
            push(signed_bits(data_value_known?data_value:script.words[data_word]),data_kind,data_origin);
        } else if(op==0x1C){
            std::int32_t value=0;
            if(imm==74){
                std::int32_t x=0,z=0,angle=0;
                if(!context.root_field1c.read(context.root_field1c.user,1,a,x)||!context.root_field1c.read(context.root_field1c.user,3,a,z)||
                   !context.angle138.read(context.angle138.user,signed_bits(std::uint32_t(x)-std::uint32_t(a.position_q12[0])),signed_bits(std::uint32_t(z)-std::uint32_t(a.position_q12[2])),angle)){r.status=Status::BadReference;return r;}
                value=signed_bits((std::uint32_t(angle)&4095u)<<12);
            }else if(imm==110){ // r607 item 112: 0x3D440 with s0 = the root actor: its +34 / +3C (selectors 1 / 3)
                std::int32_t x=0,z=0;std::uint32_t zone=0;
                if(!context.root_field1c.read(context.root_field1c.user,1,a,x)||!context.root_field1c.read(context.root_field1c.user,3,a,z)||
                   !context.cell_zone.read(context.cell_zone.user,x,z,zone)){r.status=Status::BadReference;return r;}
                value=signed_bits(zone<<12);
            }else if(!context.root_field1c.read(context.root_field1c.user,imm,a,value)){r.status=Status::BadReference;return r;}
            if(imm==30||imm==140){if(!push_clip(value)){r.status=Status::BadReference;return r;}}else
            push(value);
        } else if(op==0x22){
            std::int32_t value=0;
            if(imm==74){ // r607 item 152: 0x3D0A4 on the E0 target = yaw toward it (4547C), as 0x1A / 0x24 selector 74
                std::int32_t x=0,z=0,angle=0;
                if(!context.actor_refs.e0_field(context.actor_refs.user,a,1,x)||!context.actor_refs.e0_field(context.actor_refs.user,a,3,z)||
                   !context.angle138.read(context.angle138.user,signed_bits(std::uint32_t(x)-std::uint32_t(a.position_q12[0])),signed_bits(std::uint32_t(z)-std::uint32_t(a.position_q12[2])),angle)){r.status=Status::BadReference;return r;}
                value=signed_bits((std::uint32_t(angle)&4095u)<<12);
            }else if(!context.actor_refs.e0_field(context.actor_refs.user,a,std::uint16_t(imm),value)){r.status=Status::BadReference;return r;}
            push(value);
        } else if(op==0x20){
            std::int32_t value=0;
            if(!context.player_field20.read(context.player_field20.user,imm,a,value)){r.status=Status::BadReference;return r;}
            push(value);
        } else if(op==0x1E){
            std::int32_t value=0;
            if(imm==110){ // r607 item 112: 0x3D440 with s0 = the 0x1E target actor: its +34 / +3C (selectors 1 / 3)
                std::int32_t x=0,z=0;std::uint32_t zone=0;
                if(!context.direction_fields.camera_read(context.direction_fields.user,1,a,x)||!context.direction_fields.camera_read(context.direction_fields.user,3,a,z)||
                   !context.cell_zone.read(context.cell_zone.user,x,z,zone)){r.status=Status::BadReference;return r;}
                push(signed_bits(zone<<12));
            }else{if(!context.direction_fields.camera_read(context.direction_fields.user,imm,a,value)){r.status=Status::BadReference;return r;}push(value);}
        } else if(op==0xB0){
            const auto top=a.stack_size-1;std::uint32_t bits=0;
            if(!context.raw_word_store.literal_minus_word(context.raw_word_store.user,a,globals,a.stack[top],a.stack_kind[top],a.stack_script[top],std::uint32_t(after),script.words[after],bits)){r.status=Status::BadReference;return r;}
            push(signed_bits(bits));
        } else if(op==0x30){
            bool present=false;if(!context.actor_refs.root_present(context.actor_refs.user,present)){r.status=Status::BadReference;return r;}
            if(!present){next=a.cursor;a.flags|=2u;}
            else if(imm)a.flags_a0|=0x4000u;
            else a.flags_a0&=0xffffbfffu; //3B6F0 ADDIU zero,BFFF sign-extends the immediate mask.
        } else if(discard_stack_words(op)){
            a.stack_size-=discard_stack_words(op); //37C80 moves SP only; data/kind/origin are neither read nor cleared.
        } else if(original_empty_asl(op)){
            // The original handlers are literally JR RA / NOP, not guessed successful effects.
        } else if(op==0x3D||op==0x3F){
            const auto at=a.stack_size-1;
            if(!context.raw_word_store.selected(context.raw_word_store.user,a,op,std::uint16_t(imm),a.stack[at],a.stack_kind[at],a.stack_script[at])){r.status=Status::BadReference;return r;}
            --a.stack_size;
        } else if(op==0x4D){
            const auto at=a.stack_size-2;
            if(!context.raw_word_store.indirect(context.raw_word_store.user,a,globals,a.stack[at],a.stack_kind[at],a.stack_script[at],a.stack[at+1],a.stack_kind[at+1],a.stack_script[at+1])){r.status=Status::BadReference;return r;}
            a.stack_size-=2;
        } else if(op==0x1B||op==0x21||op==0x23||op==0x27){
            std::int32_t token=0;std::uint32_t origin=0;
            const auto& service=context.actor_field_words;
            const bool ok=op==0x1B?service.parent_reference(service.user,a,imm,token,origin):op==0x23?service.transient_reference(service.user,a,imm,token,origin):service.selected_reference(service.user,a,op,imm,token,origin);
            if(!ok){r.status=Status::BadReference;return r;}
            push(token,ValueKind::ActorFieldWordReference,origin);
        } else if(op==0x26){
            std::int32_t value=0;if(!context.shared_field26.read(context.shared_field26.user,imm,a,value)){r.status=Status::BadReference;return r;}push(value);
        } else if(op==0x1D){ // r607 item 182: 0x3E0D8 pushes 3C560([0x78A1C], imm) = &root pose word (T1L2M007.. s10 w544: 0x1D 5 ... 0x1C4)
            std::int32_t token=0;std::uint32_t origin=0;if(!context.actor_field_words.root_reference(context.actor_field_words.user,a,imm,token,origin)){r.status=Status::BadReference;return r;}push(token,ValueKind::ActorFieldWordReference,origin);
        } else if(op==0x1F){
            std::int32_t token=0;std::uint32_t origin=0;if(!context.actor_field_words.camera_reference(context.actor_field_words.user,a,imm,token,origin)){r.status=Status::BadReference;return r;}push(token,ValueKind::ActorFieldWordReference,origin);
        } else if(op==0x25){
            std::int32_t token=0;std::uint32_t origin=0;
            if(!context.actor_field_words.reference(context.actor_field_words.user,a,imm,token,origin)){r.status=Status::BadReference;return r;}
            push(token,ValueKind::ActorFieldWordReference,origin);
        } else if(op==0x28&&imm>=163&&imm<=166){ // r607 item 130
            std::uint32_t value=0;if(!context.save_words.read(context.save_words.user,0x3e8u+4u*unsigned(imm-163),value)){r.status=Status::BadProgress;return r;}
            push(signed_bits(value));
        } else if(op==0x28){
            std::int32_t value=0;if(!context.actor_refs.book_field(context.actor_refs.user,a,std::uint16_t(imm),value)){r.status=Status::BadReference;return r;}push(value);
        } else if(op==0x29){
            std::int32_t token=0;std::uint32_t origin=0;
            if(!context.book_field29.reference(context.book_field29.user,a,imm,token,origin)||token<=0||origin!=0x001c001fu){r.status=Status::BadReference;return r;}
            push(token,ValueKind::ActorFieldWordReference,origin);
        } else if(op==0x24||op==0x1A){
            const auto& field=op==0x1A?context.parent_field1a:context.iterator_field24;
            std::int32_t value=0;
            if(op==0x24&&imm==110){ // r607 item 152: 0x3D440 with s0 = the iterator actor: cell zone of its +34 / +3C (as 0x1C / 0x1E 110)
                std::int32_t x=0,z=0;std::uint32_t zone=0;
                if(!field.read(field.user,1,a,x)||!field.read(field.user,3,a,z)||!context.cell_zone.read(context.cell_zone.user,x,z,zone)){r.status=Status::BadReference;return r;}
                value=signed_bits(zone<<12);
            }else if(imm==74){
                // r607: 0x3D0A4 = 4547C(target+0x34, caller+0x34): the yaw toward the target, as for 0x1C selector 74.
                std::int32_t x=0,z=0,angle=0;
                if(!field.read(field.user,1,a,x)||!field.read(field.user,3,a,z)||
                   !context.angle138.read(context.angle138.user,signed_bits(std::uint32_t(x)-std::uint32_t(a.position_q12[0])),signed_bits(std::uint32_t(z)-std::uint32_t(a.position_q12[2])),angle)){r.status=Status::BadReference;return r;}
                value=signed_bits((std::uint32_t(angle)&4095u)<<12);
            }else if(imm==158){
                // r607: 0x3D9DC = 454CC(target+0x34, caller+0x34): the pitch toward the target (same service as 0x6C/0x6E).
                std::array<std::int32_t,3> target{};
                for(unsigned axis=0;axis<3;++axis)if(!field.read(field.user,std::int32_t(axis+1),a,target[axis])){r.status=Status::BadReference;return r;}
                std::array<std::int32_t,3> delta{};for(unsigned axis=0;axis<3;++axis)delta[axis]=signed_bits(std::uint32_t(target[axis])-std::uint32_t(a.position_q12[axis]));
                if(!context.motion3d.pitch(context.motion3d.user,delta,value)){r.status=Status::BadReference;return r;}
            }else if(!field.read(field.user,imm,a,value)){r.status=Status::BadReference;return r;}
            if(imm==30){if(!push_clip(value)){r.status=Status::BadReference;return r;}}else
            push(value);
        } else if(op==0x154){
            std::int32_t token=0;std::uint32_t origin=0;
            if(!context.actor_refs.self_reference(context.actor_refs.user,a,token,origin)||token<=0||origin!=129){r.status=Status::BadReference;return r;}
            push(token,ValueKind::ActorReference,origin);
        } else if (op==0x07) {
            if(imm>=115&&imm<=118){const auto& w=context.resource_words[unsigned(imm-115)];std::int32_t value=0;if(!w.read(w.user,value)){r.status=Status::BadReference;return r;}push(value);
            }else if(imm==26){
                if(!a.field_a4_known){r.status=Status::UnsupportedActorField;return r;}
                push(a.field_a4);
            }else if(imm==30||imm==140){std::uint32_t raw=0;
                const auto read=imm==30?context.base_animation7d.current_reference30:context.base_animation7d.primary_reference140;
                if(!read(context.base_animation7d.user,raw)){r.status=Status::BadReference;return r;}
                if(!raw){push(0);}else{
                    if(raw<context.scene_references.base){r.status=Status::BadReference;return r;}
                    const auto relative=signed_bits(raw-context.scene_references.base);const auto owner=std::uint32_t(context.scene_references.owner);std::uint32_t projected=0;
                    if(!context.scene_references.encode(relative,owner,projected)||projected!=raw){r.status=Status::BadReference;return r;}
                    push(relative,ValueKind::SceneReference,owner);
                }
            }else if(imm==146){std::int32_t value=0;if(!context.secondary_animation.read_blend(context.secondary_animation.user,value)){r.status=Status::BadReference;return r;}push(value);
            }else if(imm==145){std::int32_t value=0;if(!context.secondary_animation.total(context.secondary_animation.user,value)){r.status=Status::BadReference;return r;}push(value);
            }else if(imm==31){std::int32_t value=0;if(!context.base_animation7d.total_frames(context.base_animation7d.user,value)){r.status=Status::BadReference;return r;}push(value);
            }else if(imm==154||imm==84){std::int32_t token=0; // selector 84 (0x3D17C) and 154 (0x3D98C) both read [0x78A1C]
               std::uint32_t origin=0;if(!context.actor_refs.root_reference(context.actor_refs.user,a,token,origin)){r.status=Status::BadReference;return r;}push(token,ValueKind::ActorReference,origin);
            }else if(imm==155){std::int32_t token=0;std::uint32_t origin=0;if(!context.actor_refs.camera_reference(context.actor_refs.user,a,token,origin)){r.status=Status::BadReference;return r;}push(token,ValueKind::ActorReference,origin);
            }else if(imm==131){std::int32_t token=0;std::uint32_t origin=0;if(!context.actor_refs.book_reference(context.actor_refs.user,a,token,origin)){r.status=Status::BadReference;return r;}push(token,ValueKind::ActorReference,origin);
            }else if(imm==119){std::int32_t token=0;std::uint32_t origin=0;if(!context.actor_waypoint_link_backup.reference(context.actor_waypoint_link_backup.user,a,token,origin)){r.status=Status::BadReference;return r;}push(token,ValueKind::WaypointReference,origin);
            }else if(imm==42||imm==43||imm==44||imm==45){
                // Read table 0x76750: 42 (0x3CC8C -> 0x4547C) yaw to the current waypoint ((atan2(wp-actor x, wp-actor z)&0xFFF)<<12),
                // 44 (0x3CCC4 -> 0x453C4) source sqrt of the XZ squared sum, 45 (0x3CCE0 -> 0x4534C) 3D squared sum (q12>>6 squares).
                std::int32_t x=0,y=0,z=0;
                if(!context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,36,x)||
                   !context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,38,z)){r.status=Status::BadReference;return r;}
                if(imm==42){
                    std::int32_t angle=0;
                    if(!context.angle138.read(context.angle138.user,signed_bits(std::uint32_t(x)-std::uint32_t(a.position_q12[0])),signed_bits(std::uint32_t(z)-std::uint32_t(a.position_q12[2])),angle)){r.status=Status::BadReference;return r;}
                    push(signed_bits((std::uint32_t(angle)&4095u)<<12));
                }else if(imm==44){
                    std::int32_t value=0;
                    if(!context.distance12c.read(context.distance12c.user,a,x,z,value)){r.status=Status::BadReference;return r;}
                    push(value);
                }else{
                    if(!context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,37,y)){r.status=Status::BadReference;return r;}
                    const auto squared=squared_distance_q12(a.position_q12,{x,y,z});
                    // r607 item 111: 43 (0x3CCA8 -> 0x452CC) = 5DA54 sqrt of the same 3D sum (actor minus waypoint, SRA 6, 5FD58).
                    if(imm==43){std::int32_t root=0;if(!context.distance12c.square_root(context.distance12c.user,std::uint32_t(squared),root)){r.status=Status::BadReference;return r;}push(root);}
                    else push(squared);
                }
            }else if(imm==25){
                // r607 item 112: 0x3CB0C: (actor+A0 & 0x8800) == 0, pushed raw (sltiu -> 0x3D34C), not q12.
                push((a.flags_a0&0x8800u)==0?1:0);
            }else if(imm==109){
                // r607 item 112: 0x3D424 -> 0x454CC(actor+34, [actor+1C]+10): d = actor - current waypoint; 5FAB8 GTE SQR sf=1 on
                // IR = int16(d) (MAC = IR^2 >> 12); 5DA54 sqrt(MAC1 + MAC3); 5D734 ratan2(d.y (full word), root); (& 0xFFF) << 12.
                std::int32_t w[3]{};
                for(unsigned axis=0;axis<3;++axis)if(!context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,std::uint16_t(36+axis),w[axis])){r.status=Status::BadReference;return r;}
                std::int32_t d[3];for(unsigned axis=0;axis<3;++axis)d[axis]=signed_bits(std::uint32_t(a.position_q12[axis])-std::uint32_t(w[axis]));
                const auto sqr=[](std::int32_t v){const std::int64_t ir=std::int16_t(std::uint16_t(std::uint32_t(v)));return std::uint32_t((ir*ir)>>12);};
                std::int32_t root=0,angle=0;
                if(!context.distance12c.square_root(context.distance12c.user,sqr(d[0])+sqr(d[2]),root)||
                   !context.angle138.read(context.angle138.user,d[1],root,angle)){r.status=Status::BadReference;return r;}
                push(signed_bits((std::uint32_t(angle)&4095u)<<12));
            }else if(imm==46){
                // 3CCFC ->45424: signed SUBU/SRA6, low16 GTE SQR, XZ sum.
                // Preserve actor-minus-waypoint order: negative rounding differs.
                std::int32_t x=0,z=0;
                if(!context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,36,x)||
                   !context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,38,z)){r.status=Status::BadReference;return r;}
                push(squared_distance_q12({a.position_q12[0],0,a.position_q12[2]},{x,0,z}));
            }else if((imm>=32&&imm<=41)||imm==153||imm==173){ // r607 item 179: + 173
                std::int32_t value=0;if(!context.actor_waypoint_link_backup.read(context.actor_waypoint_link_backup.user,a,std::uint16_t(imm),value)){r.status=Status::BadReference;return r;}push(value);
            }else if(imm==160){ // r607 item 174: 0x3DA34 = raw [0x7B554]; the HUD (0x2E520 -> 0x2F870) overwrites it only from a nonzero [0x7C874]
                std::uint32_t e3=0;if(!context.scene_e3_read.read){r.status=Status::MissingService;return r;}
                if(!context.scene_e3_read.read(context.scene_e3_read.user,e3)||e3!=0){r.status=Status::UnsupportedService;return r;}
                push(static_cast<std::int32_t>(globals.hud_panel.meter_7b554));
            }else if(imm==161||imm==162){ // r607 item 156: 0x3DA50 / 0x3DA64 = raw [0x7BA74] / [0x7C844]
                std::int32_t value=0;if(!context.scene_shared161.read(context.scene_shared161.user,imm,value)){r.status=Status::BadProgress;return r;}push(value);
            }else if(imm==18||imm==19||imm==52||(imm>=7&&imm<=12)||imm==79||imm==80||(imm>=81&&imm<=83)||imm==167||imm==170||imm==101||imm==102||imm==103||imm==120||imm==121||imm==85||imm==130||(imm>=122&&imm<=124)||imm==136||imm==171||imm==133){ // 122..124, 136: r607 item 119; 171: item 128; 133: item 173
                // 136: a dialogue / narration start emitted in THIS tick (0x52D54 / 0x52E0C) is applied by the caller only after the tick;
                // whether it started a voice ('#') is not visible here, so the read is refused rather than answered from stale state.
                // r607 item 141: the LAST such event decides. A dialogue start (0x52D54 / 0x52E0C) makes the dialogue window +0 nonzero, so
                // 3D658 reads that window; when its string has the '#' voice prefix (0x52580, the same parse as ASL 0x206) the start
                // begins the voice, which item 119's policy reads as 1 (speech_countdown +5B8 is never nonzero natively). An unvoiced
                // start (voice state carried over) or a close (0x52EF0) in this tick is still refused. M004 LessonTimerFlitwick lip sync.
                bool voicedStart=false,unvoicedStart=false;std::int32_t carriedVoice=0;
                if(imm==136){
                    std::size_t last=r.event_count;
                    for(std::size_t e=0;e<r.event_count;++e)if(r.events[e].original_handler==0x52D54||r.events[e].original_handler==0x52E0C||r.events[e].original_handler==0x52EF0)last=e;
                    if(last<r.event_count){
                        std::int32_t voice=-1;
                        if(r.events[last].original_handler==0x52EF0||!context.string_voice.read||
                           !context.string_voice.read(context.string_voice.user,r.events[last].string_id,voice)){r.status=Status::BadReference;return r;}
                        if(voice<0){
                            // r607 item 170: an unvoiced start (no '#') in 0x52804 leaves the window's +5B4 / +5B8 untouched (only the
                            // '#' branch 0x528B4..0x528C8 writes them), so 3D658 reads the dialogue window 0x7C0E8 (+0 now nonzero) with
                            // its carried voice state. Selector 0x1088 = selector 136 evaluated on the dialogue window as active.
                            // T1L2M001 LessonTimerSprout (script 39 word 264 0x167 -> word 73 call -> word 28).
                            if(!context.misc_words.read(context.misc_words.user,0x1088,carriedVoice)){r.status=Status::BadReference;return r;}
                            unvoicedStart=true;
                        }else voicedStart=true;
                    }
                }
                std::int32_t value=unvoicedStart?carriedVoice:1;if(!voicedStart&&!unvoicedStart&&!context.misc_words.read(context.misc_words.user,imm,value)){r.status=Status::BadReference;return r;}
                if(imm==102){
                    // r607 item 180: a narration start emitted in THIS tick (0xE8 0x52C58 / 0x1DF 0x52CF4 -> 0x52804 clears +5A8)
                    // must be visible here, as for the dialogue flag below.
                    for(std::size_t e=0;e<r.event_count;++e)if(r.events[e].original_handler==0x52C58||r.events[e].original_handler==0x52CF4){value=0;}
                }
                if(imm==103){
                    // 0x52D54 (op 0x1E0) starts the dialogue immediately (close flag [0x7C690]=0); the caller applies the typed
                    // event only after this tick, so a dialogue start already emitted in THIS tick must be visible here.
                    for(std::size_t e=0;e<r.event_count;++e){
                        // r607 item 157: 0x52CA4 (0xF2) / 0x52DB4 (0x107) start the dialogue window the same way.
                        if(r.events[e].original_handler==0x52D54||r.events[e].original_handler==0x52E0C||r.events[e].original_handler==0x52CA4||r.events[e].original_handler==0x52DB4){value=0;}
                    }
                }
                push(value);
            }else if(imm==15){push(static_cast<std::int32_t>(a.flags&0x400000u)); // r607 item 112: 0x3CA64, raw 9C & 0x00400000 (DC3C)
            }else if(imm==16){push(static_cast<std::int32_t>(a.flags&0x800000u)); // r607 item 101: 0x3CA78, raw 9C & 0x00800000
            }else if(imm==13||imm==14||imm==138){push(static_cast<std::int32_t>(imm==14?(a.flags_a0&2u):(a.flags&(imm==13?8u:0x4000u))));
            }else if(imm==137){
                std::int32_t value=0;if(!context.scene_shared137.read(context.scene_shared137.user,value)){r.status=Status::BadReference;return r;}push(value);
            }else if(imm==27||imm==28||imm==29||imm==107||imm==108){
                std::int32_t value=0;if(!context.actor_contact_halves.read(context.actor_contact_halves.user,std::uint16_t(imm),value)){r.status=Status::BadReference;return r;}push(value);
            }else if(imm==159){
                std::int32_t token=0;std::uint32_t origin=0;
                if(!context.actor_refs.contact_reference159(context.actor_refs.user,a,token,origin)){r.status=Status::BadReference;return r;}
                push(token,ValueKind::ActorReference,origin);
            }else if(imm==129||imm==132){
                std::int32_t token=0;std::uint32_t origin=0;
                if(!(imm==129?context.actor_refs.reference:context.actor_refs.e0_reference)(context.actor_refs.user,a,token,origin)){r.status=Status::BadReference;return r;}
                push(token,ValueKind::ActorReference,origin);
            }else if(imm>=95&&imm<=98){
                std::int32_t value=0;if(!context.floor_c0.read_contact_slope(context.floor_c0.user,a,std::uint16_t(imm),value)){r.status=Status::BadReference;return r;}push(value);
            }else if(imm>=63&&imm<=73){
                std::int32_t value=0;
                if(!context.primary_input.read(context.primary_input.user,std::uint16_t(imm),value)){r.status=Status::BadReference;return r;}
                push(value);
            }else if(imm==176||imm==177){ // r607 item 117: 0x3DC1C / 0x3DC30 lbu 0x82990 / 0x82991 = save image bytes 0x570 / 0x571, raw (DC44)
                std::uint32_t value=0;if(!context.save_words.read_byte(context.save_words.user,imm==176?0x570u:0x571u,value)){r.status=Status::BadProgress;return r;}
                push(std::int32_t(value));
            }else if(imm==87){ // r607 item 112: 0x3D1C0 lbu 0x82421 (save image byte 1) << 12
                std::uint32_t value=0;if(!context.save_words.read_byte(context.save_words.user,1,value)){r.status=Status::BadProgress;return r;}
                push(std::int32_t(value<<12));
            }else if(imm==99){
                // r607 item 112: 0x3D320 lw 0x77620 << 12. 0x77620 = GP+0x28, initialised 0; its only writer 0x10354 is the cheat-sequence
                // input of 10268, not ported (native-front-end-title.h: 77620 debug word is 0 natively), so the word stays 0.
                push(0);
            }else if(imm==110){ // r607 item 112: 0x3D440 cell-zone byte at the executing actor's +34 / +3C, << 12
                std::uint32_t zone=0;if(!context.cell_zone.read(context.cell_zone.user,a.position_q12[0],a.position_q12[2],zone)){r.status=Status::BadReference;return r;}
                push(signed_bits(zone<<12));
            }else if(imm==78){
                // r607 item 112: 0x3D104 calls 45424(s0+0x34, s1+0x34); op 0x07 (0x3DC60) passes the executing actor as BOTH s0 and s1,
                // so it is the flat squared distance of the actor to itself: (0 >> 6)^2 + (0 >> 6)^2 = 0 (45424 / 5FD58 are pure).
                push(0);
            }else if(imm==169){
                // r607 item 112: 0x3DB10 lw 0x789C0 (raw). Initialised data word = 1 in EURO1.GAM; its only writer is the ASL write
                // selector 169 (0x3C890), which no scene script uses (every 0x40/0x0B 169 word in the WADs is mesh data), no gp/lui store.
                push(1);
            }else if(imm==174){
                if(globals.script_frame_counter!=0)push(1); // Source short circuit.
                else {
                    if(!context.world_text.read){r.status=Status::MissingService;return r;}
                    std::int8_t active=0;
                    if(!context.world_text.read(context.world_text.user,active)){r.status=Status::BadReference;return r;}
                    push(active!=0?1:0);
                }
            }else if(imm==111){
                std::uint32_t value=0;
                if(!context.save_words.read(context.save_words.user,0x560,value)){r.status=Status::BadProgress;return r;}
                push(signed_bits(value));
            }else if(imm==113||imm==114||(imm>=163&&imm<=166)){ // r607 item 112: 0x3D4AC / 0x3D4C0 lw 0x827FC / 0x827F8 = save image +0x3DC / +0x3D8, raw
                // r607 item 119: 163..166 (0x3DA70..0x3DAAC) lw 0x82808..0x82814 = save image +0x3E8..+0x3F4, raw (DC44)
                std::uint32_t value=0;
                if(!context.save_words.read(context.save_words.user,imm==113?0x3dcu:imm==114?0x3d8u:0x3e8u+4u*unsigned(imm-163),value)){r.status=Status::BadProgress;return r;}
                push(signed_bits(value));
            }else if(imm==51){
                std::int32_t value=0;
                if(!context.floor_c0.read_wall_angle(context.floor_c0.user,value)){r.status=Status::BadReference;return r;}
                push(value);
            }else if(imm==49||imm==50){
                std::int32_t value=0;
                const auto read=imm==49?context.floor_c0.read_ceiling_word:context.floor_c0.read_ceiling_surface;
                if(!read(context.floor_c0.user,value)){r.status=Status::BadReference;return r;}
                push(value);
            }else if(imm==47){
                std::int32_t value=0;
                if(!context.floor_c0.read_word(context.floor_c0.user,value)){r.status=Status::BadReference;return r;}
                push(value);
            }else if(imm==58){
                std::int32_t value=0;
                if(!context.floor_c0.read_word58(context.floor_c0.user,value)){r.status=Status::BadReference;return r;}
                push(value);
            }else if(imm==56){
                std::int32_t value=0;
                if(!context.floor_c0.read_word56(context.floor_c0.user,value)){r.status=Status::BadReference;return r;}
                push(value);
            }else if(imm==59||imm==60){
                // r607 item 101: 0x3CE14 / 0x3CE30: (byte +1D / +1E of the collision block & 15) << 12.
                std::int32_t value=0;
                if(!context.floor_c0.read_byte(context.floor_c0.user,imm==59?0x1du:0x1eu,value)){r.status=Status::BadReference;return r;}
                push(std::int32_t((std::uint32_t(value)&15u)<<12));
            }else if(imm==61){
                std::int32_t value=0;
                if(!context.floor_c0.read_word61(context.floor_c0.user,value)){r.status=Status::BadReference;return r;}
                push(value);
            }else if(imm==48){
                std::int32_t value=0;
                if(!context.floor_c0.read_surface(context.floor_c0.user,value)){
                    // r607 item 104 NATIVE POLICY (sound only): an actor that never ran a floor query has collision byte +4
                    // as uncleared heap memory (3484C does not write it). Only inside the shared footstep routine
                    // (push 1; 07/48; push32 8000; 1CA; bz +3; 07/48; store L; jump +2; global 81; store L; return; call;
                    // global 44; local L; ...; 1AF), where the value only picks a footstep sample, it reads as 0 =
                    // outside 1..8 = the level default footstep (global 81). Any other reader still refuses.
                    const auto i=std::size_t(r.instruction_word);const auto w=[&](std::size_t k){return k<script.count?script.words[k]:0xffffffffu;};
                    const auto local=w(i+6)>>16;
                    const bool footstep=i>=1&&w(i-1)==0x10000044u&&w(i)==0x00300007u&&w(i+1)==0x45u&&w(i+2)==0x8000u&&w(i+3)==0x1CAu&&
                        w(i+4)==0x00030014u&&w(i+5)==0x00300007u&&(w(i+6)&0xffffu)==0x41u&&w(i+7)==0x00020016u&&w(i+8)==0x00510006u&&
                        w(i+9)==w(i+6)&&w(i+10)==0xB2u&&(w(i+11)&0xffffu)==0x11u&&w(i+12)==0x002C0006u&&w(i+13)==((local<<16)|4u)&&
                        w(i+14)==0x49u&&w(i+15)==0x1AFu;
                    if(!footstep||!context.floor_c0.unqueried_surface||!context.floor_c0.unqueried_surface(context.floor_c0.user)){r.status=Status::BadReference;return r;}
                    value=0;
                }
                push(value);
            }else if(imm>=147&&imm<=149){
                std::int32_t value=0;
                if(!read_rotation_field(a,std::uint16_t(imm-143),value)){r.status=Status::UnsupportedActorField;return r;}
                if(value&0x800000)value-=0x1000000;
                push(value);
            }else if(imm>=150&&imm<=152){
                std::int32_t value=0;
                if(!context.direction_fields.read(context.direction_fields.user,imm,a,value)){r.status=Status::BadReference;return r;}
                push(value);
            }else if (imm==88) push(static_cast<std::int32_t>(context.level_identity.byte_82422)*4096);
            else if (imm==89) push(static_cast<std::int32_t>(context.level_identity.half_82424)*4096);
            else if (imm==100) push(a.waypoint_field_14!=0 ? 4096:0);
            else if (imm==128) push(0);
            else if (imm==126) {
                // Original3D5AC ->16E48: copy current scalar byte to previous,
                // return old previous slot id in Q12, advance both cursors.
                std::int32_t allocated=0;
                if (!allocate_progress_scalar(*context.progress,*context.progress_slots,allocated)) {
                    r.status=Status::BadProgress; return r;
                }
                push(static_cast<std::int32_t>(static_cast<std::uint32_t>(allocated)<<12));
            }
            else if (imm==127) {
                // Original3D5C0: allocate the next progress bit through16E88 and
                // push the returned slot id in Q12. The id is not stored on the
                // actor, unlike operation1B9.
                std::int32_t allocated=0;
                if (!allocate_progress_bit(*context.progress,*context.progress_slots,allocated)) {
                    r.status=Status::BadProgress; return r;
                }
                push(static_cast<std::int32_t>(static_cast<std::uint32_t>(allocated)<<12));
            } else {
                // Selectors1..3 are the original actor+34/+38/+3C position fields.
                std::int32_t value=0;
                if (!(imm<=3?read_position_field(a,static_cast<std::uint16_t>(imm),value):read_rotation_field(a,static_cast<std::uint16_t>(imm),value))) {
                    r.status=Status::UnsupportedActorField; return r;
                }
                push(value);
            }
        } else if(op==0x39){ // r607 item 175
            if(std::getenv("HP1_ROOTPOSE_LOG"))std::printf("ROOTPOSE39 imm=%d value=%d cursor=%u locals=%u pos=%d,%d,%d\n",imm,a.stack[a.stack_size-1],unsigned(a.cursor),unsigned(a.local_count),a.position_q12[0],a.position_q12[1],a.position_q12[2]);
            if(!context.actor_refs.player_store_position(context.actor_refs.user,a,std::uint16_t(imm),a.stack[a.stack_size-1])){r.status=Status::BadReference;return r;}--a.stack_size;
        } else if(op==0x37||op==0x3B){
            const auto store=op==0x37?context.actor_refs.root_store_position:context.actor_refs.bound_store_position;
            if(op==0x37&&std::getenv("HP1_ROOTPOSE_LOG"))std::printf("ROOTPOSE37 imm=%d value=%d cursor=%u locals=%u pos=%d,%d,%d\n",imm,a.stack[a.stack_size-1],unsigned(a.cursor),unsigned(a.local_count),a.position_q12[0],a.position_q12[1],a.position_q12[2]);
            if(!store(context.actor_refs.user,a,std::uint16_t(imm),a.stack[a.stack_size-1])){r.status=Status::BadReference;return r;}--a.stack_size;
        } else if(op==0x3A&&a.stack_kind[a.stack_size-1]==ValueKind::ActorReference){
            if(!context.actor_refs.iterator_store_reference(context.actor_refs.user,std::uint16_t(imm),a.stack[a.stack_size-1],a.stack_script[a.stack_size-1])){r.status=Status::BadReference;return r;}--a.stack_size;
        } else if(op==0x3A){
            if(!context.actor_refs.iterator_store_position(context.actor_refs.user,a,std::uint16_t(imm),a.stack[a.stack_size-1])){r.status=Status::BadReference;return r;}--a.stack_size;
        } else if(op==0x38){
            if(!context.actor_refs.camera_store_position(context.actor_refs.user,a,std::uint16_t(imm),a.stack[a.stack_size-1])){r.status=Status::BadReference;return r;}--a.stack_size;
        } else if (op==0x40) {
            if(imm>=34&&imm<=38){
                // 0x3C640/0x3C64C/0x3C658: *(current waypoint [actor+0x1C] + 0x10/0x14/0x18) = popped word (raw)
                if(!context.actor_waypoint_link_backup.store_word(context.actor_waypoint_link_backup.user,a,std::uint16_t(imm),std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            }else if(imm==119){if(!context.actor_waypoint_link_backup.store(context.actor_waypoint_link_backup.user,a,a.stack[a.stack_size-1],a.stack_script[a.stack_size-1])){r.status=Status::BadReference;return r;}
            }else if((imm==129||imm==130)&&a.stack_kind[a.stack_size-1]==ValueKind::Integer&&a.stack[a.stack_size-1]!=0){
                if(!context.actor_refs.store_link_raw(context.actor_refs.user,std::uint16_t(imm),std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            }else if(imm==129||imm==130||imm==131){
                const auto cursorOrigin=a.stack_kind[a.stack_size-1]==ValueKind::Integer?129u:a.stack_script[a.stack_size-1];
                if(!(imm==131?context.actor_refs.store_book:imm==130?context.actor_refs.store_parent:context.actor_refs.store_cursor)(context.actor_refs.user,a.stack[a.stack_size-1],cursorOrigin)){r.status=Status::BadReference;return r;}
            }else if(imm==0x34||imm==0x3d||imm==0x1a||imm==0x1b||imm==0x1c||imm==0x85||imm==0x86){
                if(!context.startup40.store){r.status=Status::MissingService;return r;}
                if(!context.startup40.store(context.startup40.user,a,unsigned(imm),std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            }else if(imm>=115&&imm<=118){const auto& w=context.resource_words[unsigned(imm-115)];if(!w.store(w.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            }else if(imm==18||imm==8||imm==47||imm==55||imm==167||imm==170||imm==85||(imm>=122&&imm<=124)){ // 122..124: r607 item 119; 8/47/55: item 155
                if(!context.misc_words.store(context.misc_words.user,imm,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            }else if(imm==161||imm==162){ // r607 item 156
                if(!context.scene_shared161.store(context.scene_shared161.user,imm,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            }else if(imm==137){
                if(!context.scene_shared137.store(context.scene_shared137.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            }else if(imm==160){globals.hud_panel.meter_7b554=std::uint32_t(a.stack[a.stack_size-1]); // r607 item 119: 0x3C804 -> [0x7B554], raw
            }else if(imm==125){ // r607 item 112: write table 0x3C750 -> 0x7D3F8, the actor category mask the frame prefix copies to 0x7D3F4
                if(!context.category_mask_7d3f8.store(context.category_mask_7d3f8.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            }else if(imm==135){ // r607 item 112: write table 0x3C7A8 -> 0x7BA88, the word of reference selector 135
                if(!context.scene_shared_ba88.store(context.scene_shared_ba88.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            }else if(imm==146){
                if(!context.secondary_animation.write_blend(context.secondary_animation.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadReference;return r;}
            }else if(imm==111){
                // 0x3C6A8: the write target is the save-image word 0x82980 (= save base + 0x560, the word read by selector 111).
                if(!context.save_words.store(context.save_words.user,0x560,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            }else if(imm>=163&&imm<=166){ // r607 item 119: write table 0x3C834.. -> 0x82808.. = save image +0x3E8..+0x3F4, raw
                if(!context.save_words.store(context.save_words.user,0x3e8u+4u*unsigned(imm-163),std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            }else if(imm==114){ // r607 item 112: write table 0x3C6CC -> 0x827F8 = save image +0x3D8 (the word read by selector 114), raw
                if(!context.save_words.store(context.save_words.user,0x3d8,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            }else if(imm==157){
                if(!context.save_control.store(context.save_control.user,std::uint32_t(a.stack[a.stack_size-1]))){r.status=Status::BadProgress;return r;}
            }else if (!(imm<=3?write_position_field(a,static_cast<std::uint16_t>(imm),a.stack[a.stack_size-1]):write_rotation_field(a,static_cast<std::uint16_t>(imm),a.stack[a.stack_size-1]))) {
                r.status=Status::UnsupportedActorField; return r;
            }
            --a.stack_size;
        } else if (op==0x50) {
            // Original3B824: pop count, pop value, push value << (count>>>12).
            // sllv uses the low five bits of the shift amount.
            const auto count=static_cast<std::uint32_t>(a.stack[a.stack_size-1]);
            const auto value=static_cast<std::uint32_t>(a.stack[a.stack_size-2]);
            --a.stack_size;
            replace_integer(signed_bits(value<<((count>>12)&31u)));
        } else if (op==0x51) {
            // Original3B858: pop count, pop value, push value >> (count>>>12).
            // srav uses the low five bits of the shift amount.
            const auto count=static_cast<std::uint32_t>(a.stack[a.stack_size-1]);
            const auto value=a.stack[a.stack_size-2];
            --a.stack_size;
            replace_integer(shift_right(value,(count>>12)&31u));
        } else if (op==0x72) {
            a.link_field_1c=a.waypoint_field_14;
        } else if (op==0x8A) {
            // Original3B7F8: pop value, set the yield bit, wait=(u16)(value>>>12).
            a.flags|=2;
            a.wait=static_cast<std::uint16_t>(
                static_cast<std::uint32_t>(a.stack[--a.stack_size])>>12);
        } else if (op==0xB1) {
            push(signed_bits(script.words[after]),ValueKind::SceneReference,std::uint32_t(context.scene_references.owner));
        } else if (op==0x206) {
            // 0x39090: string index = operand word; '#' strings yield their hex voice id, everything else -1.
            std::int32_t voice=0;
            if(!context.string_voice.read||!context.string_voice.read(context.string_voice.user,script.words[after],voice)){r.status=Status::InvalidDialogue;return r;}
            push(voice);
        } else if (op==0xD2) {
            push(signed_bits(script.words[after]));
        } else if (op==0x16C) {
            // 0x3B52C: n==0 -> 0 (no draw); n<=0xFFFF (signed) -> (d1-d2) % n; wider -> ((d1+(d2<<16))-(d3+(d4<<16))) % n.
            // The MIPS div/mfhi remainder carries the dividend's sign, exactly like C++ int32 %.
            const auto n=a.stack[a.stack_size-1];
            std::int32_t remainder=0;
            if(n!=0){
                const auto draw=[&]{++r.random_draw_count;return static_cast<std::uint32_t>(context.random.draw(context.random.owner));};
                std::uint32_t dividend=0;
                if(n<=0xFFFF){const auto first=draw();const auto second=draw();dividend=first-second;}
                else{const auto first=draw();const auto second=draw();const auto third=draw();const auto fourth=draw();dividend=(first+(second<<16))-(third+(fourth<<16));}
                const auto signedDividend=signed_bits(dividend);
                if(signedDividend==std::numeric_limits<std::int32_t>::min()&&n==-1){r.status=Status::ArithmeticTrap;return r;}
                remainder=signedDividend%n;
            }
            replace_integer(remainder);
        } else if (op==0xBD) {
            const auto range=static_cast<std::uint32_t>(a.stack[a.stack_size-1]);
            std::uint32_t drawn=0;
            if (range!=0) {
                const bool power_of_two=(range&(range-1))==0;
                if (range<=0xFFFF) {
                    // Source3B378/3B3EC uses ONE draw for every small range,
                    // including non-powers of two; only wider ranges draw twice.
                    ++r.random_draw_count;const auto value=context.random.draw(context.random.owner);
                    drawn=power_of_two?value&(range-1):value%range;
                } else {
                    const auto first=static_cast<std::uint32_t>(
                        context.random.draw(context.random.owner));
                    const auto second=static_cast<std::uint32_t>(
                        context.random.draw(context.random.owner));
                    r.random_draw_count+=2;
                    const auto combined=static_cast<std::uint32_t>(first+(second<<16));
                    drawn=power_of_two ? combined&(range-1):combined%range;
                }
            }
            replace_integer(signed_bits(drawn));
        } else if (op==0x11B) {
            a.field_b4=a.stack[a.stack_size-1];
            a.field_b0=a.stack[a.stack_size-2];
            a.stack_size-=2;
        } else if(op==0xA4){
            a.flags|=script.words[after];
        } else if(op==0xA5){
            a.flags&=~script.words[after];
        } else if (op==0x15E) {
            if (script.words[after]) a.flags_a0|=0x80;
            else a.flags_a0&=~std::uint32_t{0x80};
        } else if (op==0x1BA) {
            //37E90: pop raw value, lazy16E88 only whenC2==0, then16F48.
            //16F48 tests raw nonzero, not value>>12; no actor9C/A0/dirty store.
            auto nextProgress=*context.progress;ProgressAllocation nextAllocation;
            auto slot=std::int32_t(a.progress_slot_c2);const bool allocate=slot==0;
            if(allocate){nextAllocation=*context.progress_slots;
                if(!allocate_progress_bit(nextProgress,nextAllocation,slot)){r.status=Status::BadProgress;return r;}
            }
            if(!set_progress_bit(nextProgress,slot,a.stack[a.stack_size-1]!=0)){r.status=Status::BadProgress;return r;}
            *context.progress=nextProgress;
            if(allocate){*context.progress_slots=nextAllocation;a.progress_slot_c2=std::uint16_t(slot);}
            --a.stack_size;
        } else if (op==0x1B9) {
            if (a.progress_slot_c2==0) {
                std::int32_t allocated=0;
                if (!allocate_progress_bit(*context.progress,*context.progress_slots,allocated)) {
                    r.status=Status::BadProgress; return r;
                }
                a.progress_slot_c2=static_cast<std::uint16_t>(allocated);
            }
            bool bit=false;
            if (!progress_bit(*context.progress,a.progress_slot_c2,bit)) {
                r.status=Status::BadProgress; return r;
            }
            push(bit ? 4096:0);
        } else if (op==0x0C) {
            TriggerRegistration registration;
            registration.slot=static_cast<std::uint16_t>(trigger_slot);
            registration.target_word=trigger_target;
            registration.type=script.words[trigger_target];
            registration.fourth=script.words[trigger_target+1];
            registration.argument=signed_bits(registration.fourth);
            registration.continuation_word=trigger_continuation;
            registration.instruction_word=a.cursor;
            registration.original_handler=info->original_handler;
            if (registration.type==0x40) {
                registration.argument=signed_bits(
                    static_cast<std::uint32_t>(registration.fourth-1)>>12);
            } else if (registration.type==0x10) {
                // Original3B9A0..3B9E4 is int32(raw)%90+2 with truncation toward
                // zero, confirmed by exact instruction emulation over a wide
                // signed sweep.
                const auto raw=static_cast<std::int32_t>(
                    context.random.draw(context.random.owner));
                ++r.random_draw_count;
                registration.argument=static_cast<std::int32_t>(
                    static_cast<std::uint32_t>(raw%90+2));
            } else if (registration.type==8) {
                registration.fourth=0;
            }
            if(context.trigger_storage.store){
                if(!context.trigger_storage.store(context.trigger_storage.user,script,registration)){r.status=Status::BadReference;return r;}
                ++r.trigger_applied_count;
            }
            if(registration.type==8)a.flags|=0x100;
            r.triggers.push_back(registration);++r.trigger_count;
        } else if (op==0xAB) {
            // Original55E5C: clear the low twelve bits of the top word in place.
            replace_integer(signed_bits(
                static_cast<std::uint32_t>(a.stack[a.stack_size-1])&0xFFFFF000u));
        } else if (op==0x54) {
            // Original3EDB8: pop the model reference into actor+C8. A zero
            // operand stores the original NULL and then clears both flag bits;
            // otherwise actor+A0 bit0x20 follows model+5C and actor+9C bit0x80
            // follows the model+54/model+58 condition (item 219: the first face record's
            // +0x12 bit 0x100 when model+54 == 1, else cleared as 3EE54 does).
            const auto reference=static_cast<std::uint32_t>(a.stack[--a.stack_size]);
            a.model_reference={a.stack_kind[a.stack_size]==ValueKind::SceneReference||reference!=0,reference};
            if (bound_flag_a0_20) a.flags_a0|=0x20;
            else a.flags_a0&=~std::uint32_t{0x20};
            if (bound_flag_9c_80) a.flags|=0x80u; else a.flags&=~std::uint32_t{0x80};
        } else if (op==0x1E4) {
            // Original3EE68: pop the animation reference into actor+CC. No flag,
            // no dereference and no validation: the original stores the word
            // unchanged, so zero is the original NULL animation.
            const auto reference=static_cast<std::uint32_t>(a.stack[--a.stack_size]);
            a.animation_reference={a.stack_kind[a.stack_size]==ValueKind::SceneReference||reference!=0,reference};
        } else if (op==0xEC || op==0x170 || op==0x171 || op==0xED || op==0x1E7 || op==0x181) {
            // 3E458 with a non-null anchor publishes the unlink + insert-after
            // as a typed request; the caller owns list order. With a null anchor
            // 3E4B0..3E4C8 rewinds pc by one word and sets actor+9C bit2, so the
            // native cursor stays on this word and the quantum yields.
            if(list_move_immediate){
                const auto applied=list_apply.apply(list_apply.user,a);
                if(applied==ActorListApplyOutcome::Refused){r.status=Status::BadReference;return r;}
                if(applied==ActorListApplyOutcome::Retry){next=a.cursor;a.flags|=2;}
            } else if (list_move_retry) {
                next=a.cursor; a.flags|=2;
            } else if (list_move_publish) {
                ActorListMoveRequest move;
                move.actor_id=context.actor_id;
                move.anchor_actor_id=list_service.root_actor_id;
                move.anchor_next_actor_id=list_service.root_next_actor_id;
                move.instruction_word=a.cursor;
                move.original_handler=info->original_handler;
                r.list_moves[r.list_move_count++]=move;
            }
        } else if (op==0x118) {
            // Original37AC0: lw v0,0x789AC; addiu v0,v0,1; sw v0,0x789AC. It
            // runs after every validation above, so it commits only with the
            // instruction; addiu wraps at32 bits.
            globals.script_frame_counter=signed_bits(
                static_cast<std::uint32_t>(globals.script_frame_counter)+1u);
            r.script_frame_counter=globals.script_frame_counter;
            r.script_owns_frame=globals.script_frame_counter!=0;
        } else if (op==0x119) {
            // Original37AE0: lw v0,0x789AC; beq v0,zero,end; addiu v0,v0,-1;
            // sw v0,0x789AC. A zero counter takes the branch and stores nothing,
            // so this is a saturating decrement, not a refusal: the dispatcher
            // still consumes the width0 instruction exactly as the original does.
            if (globals.script_frame_counter!=0)
                globals.script_frame_counter=signed_bits(
                    static_cast<std::uint32_t>(globals.script_frame_counter)-1u);
            r.script_frame_counter=globals.script_frame_counter;
            r.script_owns_frame=globals.script_frame_counter!=0;
        } else if (op==0x8D || op==0xB3) a.flags|=6;
        if(g_op_trace){g_op_trace->push_back((std::uint64_t(a.cursor)<<16)|op);}
        // r607 item 113 diagnostic: HP1_TRACE_WORDS="lo,hi,count" prints stack top + position after each word in [lo, hi] of scripts
        // with exactly `count` words (debug only; no effect on execution).
        {static const auto trace=[]{struct T{bool on=false;unsigned long lo=0,hi=0,count=0;}t;if(const char* e=std::getenv("HP1_TRACE_WORDS")){
             if(std::sscanf(e,"%lu,%lu,%lu",&t.lo,&t.hi,&t.count)==3)t.on=true;}return t;}();
         if(trace.on&&a.cursor>=trace.lo&&a.cursor<=trace.hi&&(trace.count==0||script.count==trace.count))
             std::printf("VMW actor=%d word=%u op=%X sp=%u top=%d pos=%d,%d,%d\n",int(context.actor_id),unsigned(a.cursor),unsigned(op),unsigned(a.stack_size),
                 a.stack_size?int(a.stack[a.stack_size-1]):0,int(a.position_q12[0]),int(a.position_q12[1]),int(a.position_q12[2]));}
        // Existing sound callbacks have not all exposed their request-buffer
        // write sets. Invalidate that knowledge rather than publishing stale
        // packet bytes as known after a later source audio operation.
        if((op==0x9E||op==0x9C||op==0x99||op==0xDE||op==0xDD||op==0xD0||op==0xD1||op==0x9D||op==0xA7||op==0x98||op==0xE1||op==0xE5||op==0x121||op==0x9A)&&context.audio_position9b.invalidate_request&&
           !context.audio_position9b.invalidate_request(context.audio_position9b.user)){r.status=Status::BadReference;return r;}
        a.cursor=next; ++r.executed;
        if (a.flags&0x12) { r.status=(a.flags&4) ? Status::Stopped:Status::Yielded; return r; }
    }
    r.status=Status::BudgetExceeded; return r;
}
} // namespace hp1_native::gameplay
