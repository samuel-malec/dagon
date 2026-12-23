#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <limits>

#include "codegen.hpp"

namespace qthu::ct2qjs {
    void codegen::emit_fn_join(const lowered_insn &insn) {
        auto else_label = make_label();
        auto endif_label = make_label();
        auto check_label = make_label();

        builder.add_instr(as::get_loc_(insn.slots_in[0]));
        builder.add_instr(as::is_undefined_());
        builder.add_instr(as::if_true_(else_label));
        builder.add_instr(as::get_loc_(insn.slots_in[0]));
        builder.add_instr(as::goto_(endif_label));

        builder.add_label(else_label);
        builder.add_instr(as::get_loc_(insn.slots_in[1]));
        builder.add_instr(as::is_undefined_());
        builder.add_instr(as::if_false_(check_label));
        builder.add_instr(as::throw_());

        builder.add_label(check_label);
        builder.add_instr(as::get_loc_(insn.slots_in[1]));

        builder.add_label(endif_label);
        builder.add_instr(as::put_loc_(insn.slots_out[0]));
    }

    void codegen::emit_fn_opt(const lowered_insn &insn) {
        auto then_label = make_label();
        auto end_label = make_label();

        builder.add_instr(as::get_loc_(insn.slots_in[0]));
        builder.add_instr(as::if_true_(then_label));

        builder.add_instr(as::undefined_());
        builder.add_instr(as::put_loc_(insn.slots_out[0]));
        builder.add_instr(as::goto_(end_label));

        builder.add_label(then_label);
        builder.add_instr(as::get_loc_(insn.slots_in[1]));
        builder.add_instr(as::put_loc_(insn.slots_out[0]));

        builder.add_label(end_label);
    }

    // digits, or digits.digits
    static std::optional<double> parse_number(const std::string &text) {
        const size_t dot = text.find('.');
        const std::string whole = text.substr(0, dot);
        const std::string fraction = dot == std::string::npos ? "0" : text.substr(dot + 1);

        for (const std::string &part: {whole, fraction})
            if (part.empty() || !std::ranges::all_of(part, [](unsigned char c) { return c >= '0' && c <= '9'; }))
                return std::nullopt;

        return std::strtod(text.c_str(), nullptr);
    }

    void codegen::emit_number(double value, uint32_t owner_fn_id) {
        if (value <= std::numeric_limits<int32_t>::max() && value == std::trunc(value)) {
            builder.add_instr(as::push_i32_(static_cast<int32_t>(value)));
            return;
        }

        auto &cpool = patches[1 + owner_fn_id].cpool;
        builder.add_instr(as::push_const_(static_cast<int32_t>(cpool.size())));
        cpool.push_back(value);
    }

    void codegen::emit_builtin(const lowered_insn &insn, uint32_t owner_fn_id) {
        auto get1 = [&](const lowered_insn &insn) {
            builder.add_instr(as::get_loc_(insn.slots_in[0]));
        };

        auto get2 = [&](const lowered_insn &insn) {
            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::get_loc_(insn.slots_in[1]));
        };

        auto get_n = [&](const lowered_insn &insn, int n) {
            for (int i = 0; i < n; ++i)
                builder.add_instr(as::get_loc_(insn.slots_in[i]));
        };

        auto binary_insn = [&](const lowered_insn &li, const as::instruction &asi) {
            get2(insn);
            builder.add_instr(asi);
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
        };

        auto name = ir.st.name_of(insn.resolved.target);
        if (name == "qjs_val_dup" || name == "qjs_val_dup") {
            get1(insn);
            builder.add_instr(as::dup_());
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            builder.add_instr(as::put_loc_(insn.slots_out[1]));
            return;
        }

        if (name == "qjs_val_drop")
            return;

        if (name == "qjs_val_move") {
            get1(insn);
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_copy") {
            get1(insn);
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_push") {
            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::get_length_());
            builder.add_instr(as::get_loc_(insn.slots_in[1]));
            builder.add_instr(as::put_array_el_());
            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_pop") {
            // the outputs may share a slot with the input, so both stay on the stack until the end
            auto empty_label = make_label();
            auto end_label = make_label();

            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::get_length_());
            builder.add_instr(as::if_false_(empty_label));

            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::get_length_());
            builder.add_instr(as::push_i32_(1));
            builder.add_instr(as::sub_());
            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::swap_());
            builder.add_instr(as::get_array_el_());

            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::get_length_());
            builder.add_instr(as::push_i32_(1));
            builder.add_instr(as::sub_());
            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::swap_());
            builder.add_instr(as::put_field_(bc::js_atom_length));
            builder.add_instr(as::goto_(end_label));

            builder.add_label(empty_label);
            builder.add_instr(as::undefined_());

            builder.add_label(end_label);
            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::put_loc_(insn.slots_out[1]));
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_join") {
            auto else_label = make_label();
            auto endif_label = make_label();

            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::is_undefined_());
            builder.add_instr(as::if_true_(else_label));
            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            builder.add_instr(as::goto_(endif_label));

            builder.add_label(else_label);
            builder.add_instr(as::get_loc_(insn.slots_in[1]));
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            builder.add_label(endif_label);
            return;
        }

        // bot is `undefined`: the identity of qjs_val_join, and what fn_opt yields for a false condition
        if (name == "qjs_val_bot") {
            builder.add_instr(as::undefined_());
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_is_undef") {
            get1(insn);
            builder.add_instr(as::is_undefined_());
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_is_num" || name == "qjs_val_is_bool" || name == "qjs_val_is_str") {
            const char *type = name == "qjs_val_is_num" ? "number" : name == "qjs_val_is_bool" ? "boolean" : "string";
            get1(insn);
            builder.add_instr(as::typeof_());
            builder.add_instr(as::push_atom_value_(static_cast<int32_t>(register_atom(type))));
            builder.add_instr(as::strict_eq_());
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_add") {
            binary_insn(insn, as::add_());
            return;
        }

        if (name == "qjs_val_sub") {
            binary_insn(insn, as::sub_());
            return;
        }

        if (name == "qjs_val_neg") {
            get1(insn);
            builder.add_instr(as::neg_());
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_mul") {
            binary_insn(insn, as::mul_());
            return;
        }

        if (name == "qjs_val_div") {
            binary_insn(insn, as::div_());
            return;
        }

        if (name == "qjs_val_rem") {
            binary_insn(insn, as::mod_());
            return;
        }

        if (name == "qjs_val_eq") {
            binary_insn(insn, as::eq_());
            return;
        }

        if (name == "qjs_val_ne") {
            binary_insn(insn, as::neq_());
            return;
        }

        if (name == "qjs_val_seq") {
            binary_insn(insn, as::strict_eq_());
            return;
        }

        if (name == "qjs_val_sne") {
            binary_insn(insn, as::strict_neq_());
            return;
        }

        if (name == "qjs_val_lt") {
            binary_insn(insn, as::lt_());
            return;
        }

        if (name == "qjs_val_le") {
            binary_insn(insn, as::lte_());
            return;
        }

        if (name == "qjs_val_ge") {
            binary_insn(insn, as::gte_());
            return;
        }

        if (name == "qjs_val_gt") {
            binary_insn(insn, as::gt_());
            return;
        }

        if (name == "qjs_val_ashl") {
            get2(insn);
            builder.add_instr(as::shl_());
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_ashr") {
            get2(insn);
            builder.add_instr(as::sar_());
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_cons_obj") {
            builder.add_instr(as::object_());
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_cons_arr") {
            builder.add_instr(as::array_from_(0));
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_get") {
            binary_insn(insn, as::get_array_el_());
            return;
        }

        if (name == "qjs_val_set") {
            builder.add_instr(as::get_loc_(insn.slots_in[0]));
            builder.add_instr(as::dup_());
            builder.add_instr(as::get_loc_(insn.slots_in[1]));
            builder.add_instr(as::get_loc_(insn.slots_in[2]));
            builder.add_instr(as::put_array_el_());
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name.starts_with("qjs_val_cons_")) {
            // std::string x = "qjs_val_cons_";
            // size_t offset = x.length();
            size_t offset = 13;
            auto suffix = name.substr(offset);

            if (suffix == "true") {
                builder.add_instr(as::push_true_());
                builder.add_instr(as::put_loc_(insn.slots_out[0]));
                return;
            }

            if (suffix == "false") {
                builder.add_instr(as::push_false_());
                builder.add_instr(as::put_loc_(insn.slots_out[0]));
                return;
            }

            if (suffix == "undef") {
                builder.add_instr(as::undefined_());
                builder.add_instr(as::put_loc_(insn.slots_out[0]));
                return;
            }

            if (suffix.starts_with("str_")) {
                int index{};
                auto [sptr, sec] = std::from_chars(suffix.data() + 4, suffix.data() + suffix.size(), index);

                if (sec != std::errc() || sptr != suffix.data() + suffix.size() || index < 0 || static_cast<size_t>(index) >= ir.st.strings.size())
                    throw std::runtime_error(std::string(name) + ": invalid string-pool index");

                uint32_t atom_index = register_atom(ir.st.strings[index]);
                builder.add_instr(as::push_atom_value_(static_cast<int32_t>(atom_index)));
                builder.add_instr(as::put_loc_(insn.slots_out[0]));
                return;
            }

            const auto value = parse_number(std::string(suffix));
            if (!value)
                throw std::runtime_error(std::string(name) + std::string(" argument of cons_ is not a number"));
            if (std::isinf(*value))
                throw std::runtime_error(std::string(name) + ": numeric literal is out of range for a double");

            emit_number(*value, owner_fn_id);
            builder.add_instr(as::put_loc_(insn.slots_out[0]));

            return;
        }

        if (name == "qjs_val_lnot") {
            get1(insn);
            builder.add_instr(as::lnot_());
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_bnot") {
            get1(insn);
            builder.add_instr(as::not_());
            builder.add_instr(as::put_loc_(insn.slots_out[0]));
            return;
        }

        if (name == "qjs_val_and") {
            binary_insn(insn, as::and_());
            return;
        }

        if (name == "qjs_val_or") {
            binary_insn(insn, as::or_());
            return;
        }

        if (name == "qjs_val_xor") {
            binary_insn(insn, as::xor_());
            return;
        }

        if (name == "qjs_val_assert") {
            auto label = make_label();
            get1(insn);
            builder.add_instr(as::if_true_(label));
            builder.add_instr(as::throw_());
            builder.add_label(label);
            return;
        }

        throw std::runtime_error(std::string("unimplemented builtin: ") + std::string(name));
    }
}
