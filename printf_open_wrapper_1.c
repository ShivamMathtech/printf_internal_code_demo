int _IO_vfprintf_internal(FILE *fp, const char *fmt, va_list ap, int mode) {
    const char *p = fmt;
    char local_buffer[BUFSIZE];   // Temporary formatting buffer
    int chars_written = 0;

    while (*p) {
        if (*p != '%') {
            // Literal character → write directly to FILE buffer
            _IO_putc(*p, fp);
            chars_written++;
            p++;
            continue;
        }

        // ---------- Parse Format Specifier ----------
        p++; // skip '%'

        // 1. Parse FLAGS
        int left_align = 0, show_sign = 0, space_sign = 0, alt_form = 0, zero_pad = 0;
        while (*p == '-' || *p == '+' || *p == ' ' || *p == '#' || *p == '0') {
            switch (*p) {
                case '-': left_align = 1; break;
                case '+': show_sign = 1; break;
                case ' ': space_sign = 1; break;
                case '#': alt_form = 1; break;
                case '0': zero_pad = 1; break;
            }
            p++;
        }

        // 2. Parse WIDTH
        int width = 0;
        if (*p == '*') {
            width = va_arg(ap, int);
            p++;
        } else {
            while (isdigit(*p)) {
                width = width * 10 + (*p - '0');
                p++;
            }
        }

        // 3. Parse PRECISION
        int precision = -1;
        if (*p == '.') {
            p++;
            if (*p == '*') {
                precision = va_arg(ap, int);
                p++;
            } else {
                precision = 0;
                while (isdigit(*p)) {
                    precision = precision * 10 + (*p - '0');
                    p++;
                }
            }
        }

        // 4. Parse LENGTH MODIFIER
        enum { NONE, HH, H, L, LL, J, Z, T, CAPITAL_L } length = NONE;
        if (*p == 'h') {
            if (*(p+1) == 'h') { length = HH; p += 2; }
            else { length = H; p++; }
        } else if (*p == 'l') {
            if (*(p+1) == 'l') { length = LL; p += 2; }
            else { length = L; p++; }
        } else if (*p == 'j') { length = J; p++; }
        else if (*p == 'z') { length = Z; p++; }
        else if (*p == 't') { length = T; p++; }
        else if (*p == 'L') { length = CAPITAL_L; p++; }

        // 5. Parse CONVERSION SPECIFIER
        char spec = *p++;
        char *str = local_buffer;

        switch (spec) {
            case 'd': case 'i': {
                long long val;
                if (length == L) val = va_arg(ap, long);
                else if (length == LL) val = va_arg(ap, long long);
                else val = va_arg(ap, int);
                str = _itoa(val, local_buffer, 10, show_sign, space_sign);
                break;
            }
            case 'u': case 'o': case 'x': case 'X': {
                unsigned long long val;
                if (length == L) val = va_arg(ap, unsigned long);
                else if (length == LL) val = va_arg(ap, unsigned long long);
                else val = va_arg(ap, unsigned int);
                int base = (spec == 'o') ? 8 : (spec == 'u') ? 10 : 16;
                str = _utoa(val, local_buffer, base, (spec == 'X'));
                break;
            }
            case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': {
                long double val;
                if (length == CAPITAL_L) val = va_arg(ap, long double);
                else val = va_arg(ap, double);
                str = _dtoa(val, precision, spec); // floating point to string
                break;
            }
            case 'c': {
                int ch = va_arg(ap, int);
                local_buffer[0] = (char)ch;
                local_buffer[1] = '\0';
                str = local_buffer;
                break;
            }
            case 's': {
                char *s = va_arg(ap, char *);
                if (!s) s = "(null)";
                str = s;
                break;
            }
            case 'p': {
                void *ptr = va_arg(ap, void *);
                str = _pointer_to_hex(ptr, local_buffer);
                break;
            }
            case 'n': {
                int *count_ptr = va_arg(ap, int *);
                *count_ptr = chars_written;
                continue; // nothing printed
            }
            case '%': {
                local_buffer[0] = '%';
                local_buffer[1] = '\0';
                str = local_buffer;
                break;
            }
        }

        // ---------- Apply WIDTH, PRECISION, PADDING ----------
        int len = strlen(str);
        if (precision >= 0 && len > precision)
            len = precision;

        if (!left_align && width > len) {
            // Add padding before
            for (int i = 0; i < width - len; i++)
                _IO_putc(zero_pad ? '0' : ' ', fp);
        }

        // Write formatted content
        for (int i = 0; i < len; i++)
            _IO_putc(str[i], fp);

        if (left_align && width > len) {
            // Add padding after
            for (int i = 0; i < width - len; i++)
                _IO_putc(' ', fp);
        }

        chars_written += (width > len) ? width : len;
    }

    return chars_written;
}
