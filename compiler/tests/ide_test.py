import asyncio, time
from playwright.async_api import async_playwright
XSS = 'ENTEGER x = 1!\nPRENT "<img src=x onerror=window.__pwned=1>", x, "\\n"! // <script>window.__pwned=2</script>\n<b>bold</b>!\n'
LONG = 'ENTEGER x = 1!\nPRENT ' + ', '.join(['x'] * 200) + ', "\\n"!\n' + '\n'.join(f'x = x + {i}!' for i in range(60)) + '\nPRENT x!\n'
BIG = 'ENTEGER s = 0!\n' + 's = s + 1!\n' * 6000 + 'PRENT s!\n'
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(**({'executable_path': __import__('os').environ['CHROME']} if 'CHROME' in __import__('os').environ else {}))
        pg = await b.new_page(viewport={'width': 1440, 'height': 1000}, color_scheme='dark')
        errs = []
        pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto('file://' + __import__('os').path.abspath(__import__('os').path.join(__import__('os').path.dirname(__file__), '..', '..', 'ide', 'index.html')) + ''); await pg.wait_for_timeout(1200)
        R = {}
        # 1. XSS
        await pg.fill('#src', XSS); await pg.click('#run'); await pg.wait_for_timeout(1200)
        for t in ['problems', 'tokens', 'ast', 'symbols', 'tac', 'data']:
            await pg.click(f'.tab[data-tab={t}]'); await pg.wait_for_timeout(150)
        R['xss_executed'] = await pg.evaluate('window.__pwned || 0')
        R['xss_img_elements'] = await pg.evaluate('document.querySelectorAll("img").length')
        # 2. shortcut when focus is outside the editor
        await pg.fill('#src', 'PRENT "shortcut ok"!'); await pg.click('.tab[data-tab=tokens]')
        await pg.keyboard.press('Control+Enter'); await pg.wait_for_timeout(1000)
        R['ctrl_enter_outside_editor'] = 'shortcut ok' in await pg.inner_text('#outbox')
        await pg.fill('#src', 'PRENT "f5 ok"!'); await pg.click('#outbox')
        await pg.keyboard.press('F5'); await pg.wait_for_timeout(1500)
        R['f5_runs_compiler'] = 'f5 ok' in await pg.inner_text('#outbox')
        # 3. long lines: scroll sync
        await pg.goto('file://' + __import__('os').path.abspath(__import__('os').path.join(__import__('os').path.dirname(__file__), '..', '..', 'ide', 'index.html')) + ''); await pg.wait_for_timeout(1000)
        await pg.fill('#src', LONG)
        await pg.evaluate('document.getElementById("src").scrollLeft = 600; document.getElementById("src").scrollTop = 500; document.getElementById("src").dispatchEvent(new Event("scroll"))')
        await pg.wait_for_timeout(200)
        R['scroll_sync'] = await pg.evaluate('[src.scrollLeft, hl.scrollLeft, src.scrollTop, hl.scrollTop, gut.scrollTop]')
        # 4. typing latency in a big file
        await pg.evaluate("(s) => { src.value = s; src.dispatchEvent(new Event('input')); }", BIG); await pg.wait_for_timeout(500)
        await pg.click('#src'); await pg.keyboard.press('Control+End')
        t = time.time()
        await pg.keyboard.type('PRENT 1!', delay=0)
        R['typing_8_chars_6000_lines_ms'] = int((time.time() - t) * 1000)
        t = time.time(); await pg.click('#run'); await pg.wait_for_function('document.getElementById("outbox").innerText.includes("6000") || document.getElementById("outbox").innerText.includes("EduMIPS64 can load")', timeout=30000)
        R['compile_6000_lines_ms'] = int((time.time() - t) * 1000)
        # 5. 1 MB output
        await pg.fill('#src', 'SAMTANG (1) PRENT "spam "!'); t = time.time(); await pg.click('#run')
        await pg.wait_for_function('document.getElementById("outbox").innerText.includes("1 MB")', timeout=30000)
        R['huge_output_ms'] = int((time.time() - t) * 1000)
        # 6. enter keeps indentation
        await pg.fill('#src', 'SAMTANG (1) {'); await pg.click('#src'); await pg.keyboard.press('Control+End'); await pg.keyboard.press('Enter')
        R['auto_indent_after_brace'] = repr(await pg.input_value('#src'))
        # 7. tab + undo
        await pg.fill('#src', 'PRENT 1!'); await pg.click('#src'); await pg.keyboard.press('Home'); await pg.keyboard.press('Tab'); await pg.keyboard.press('Control+z')
        R['undo_after_tab'] = repr(await pg.input_value('#src'))
        # 8. runtime error visibility
        await pg.fill('#src', 'ENTEGER z = 0!\nPRENT "a"!\nPRENT 5 / z!'); await pg.click('#run'); await pg.wait_for_timeout(1000)
        R['runtime_error_tab_dot'] = await pg.get_attribute('.tab[data-tab=problems] i', 'class')
        R['runtime_error_in_problems'] = 'division' in (await pg.inner_text('#tp')).lower()
        R['errors'] = errs
        for k, v in R.items(): print(f'{k}: {v}')
        await b.close()
asyncio.run(main())
