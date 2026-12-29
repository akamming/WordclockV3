function startLedPreview() {
    var grid = document.getElementById('led-grid');
    var pixels = [];
    var status = document.getElementById('led-preview-status');
    var pending = false;
    var activeRequest = null;
    var letters = [
        'HETEISGVIJF',
        'TIENSWZVOOR',
        'OVERMTKWART',
        'HALFSPHOVER',
        'VOORTHGEENS',
        'TWEEPVCDRIE',
        'VIERVIJFZES',
        'ZEVENONEGEN',
        'ACHTIENSELF',
        'TWAALFBFUUR'
    ].join('');

    for (var i = 0; i < letters.length; i++) {
        var pixel = document.createElement('span');
        pixel.className = 'led-pixel';
        pixel.textContent = letters[i];
        grid.appendChild(pixel);
        pixels.push(pixel);
    }
    pixels = pixels.concat(Array.from(document.querySelectorAll('.led-corner')));

    function setStatus(message) {
        if (status.textContent !== message) status.textContent = message;
    }

    function previewChannel(value, scale) {
        var linear = value * scale / 255;
        var srgb = linear <= 0.0031308
            ? linear * 12.92
            : 1.055 * Math.pow(linear, 1 / 2.4) - 0.055;
        return Math.round(srgb * 255);
    }

    function isForeground() {
        return document.visibilityState === 'visible' && document.hasFocus();
    }

    function pause() {
        if (!activeRequest) return;
        var request = activeRequest;
        activeRequest = null;
        pending = false;
        request.abort();
    }

    function update() {
        if (!isForeground() || pending) return;
        pending = true;
        var request = new XMLHttpRequest();
        activeRequest = request;
        request.open('GET', '/ledstate', true);
        request.responseType = 'arraybuffer';
        request.timeout = 3000;
        request.onload = function () {
            if (!isForeground()) return;
            if (request.status !== 200 || !request.response || request.response.byteLength !== pixels.length * 3) {
                setStatus('Niet beschikbaar');
                var effect = document.getElementById('current-effect');
                if (effect) effect.textContent = 'Niet beschikbaar';
                return;
            }
            var colors = new Uint8Array(request.response);
            var max = 0;
            for (var i = 0; i < colors.length; i++) {
                if (colors[i] > max) max = colors[i];
            }
            var scale = max > 0 && max < 128 ? 128 / max : 1;
            for (var i = 0; i < pixels.length; i++) {
                var offset = i * 3;
                var color = 'rgb('
                    + previewChannel(colors[offset], scale) + ','
                    + previewChannel(colors[offset + 1], scale) + ','
                    + previewChannel(colors[offset + 2], scale) + ')';
                if (i < letters.length) {
                    pixels[i].style.color = color === 'rgb(0,0,0)' ? '#3d4a4e' : color;
                } else {
                    pixels[i].style.backgroundColor = color;
                }
            }
            setStatus('Live');
            var effect = document.getElementById('current-effect');
            var mode = request.getResponseHeader('X-Display-Mode');
            var modes = [
                'Simpel', 'Zachte overgangen', 'Letters omhoog', 'Letters omlaag',
                'Exploderende letters', 'Willekeurig', 'The Matrix', 'Heart', 'Fire',
                'Plasma', 'Stars', 'Wake-up', 'Horizontale strepen', 'Verticale strepen',
                'Willekeurige stippen', 'Willekeurige strepen', 'Draaiende lijn', 'Rood',
                'Groen', 'Blauw', 'Gele zandloper', 'Groene zandloper', 'Update',
                'Update voltooid', 'Update mislukt', 'Wifi instellen', 'Kerstboom',
                'Jingle Bells', 'Vrolijk Kerstmis', 'Gelukkig Nieuwjaar', 'Pong',
                'Ripple', 'Ripple in kleuren', 'Poollicht', 'DNA-spiraal', 'Ruimteschepen'
            ];
            if (effect) effect.textContent = mode !== null && modes[Number(mode)] || 'Niet beschikbaar';
        };
        request.onerror = request.ontimeout = function () {
            if (!isForeground()) return;
            setStatus('Niet beschikbaar');
            var effect = document.getElementById('current-effect');
            if (effect) effect.textContent = 'Niet beschikbaar';
        };
        request.onloadend = function () {
            if (activeRequest === request) {
                activeRequest = null;
                pending = false;
            }
        };
        request.send();
    }

    document.addEventListener('visibilitychange', function () {
        if (document.visibilityState === 'visible') update();
        else pause();
    });
    window.addEventListener('blur', pause);
    window.addEventListener('focus', update);

    update();
    setInterval(update, 500);
}

