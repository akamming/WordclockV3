function startLedPreview() {
    var grid = document.getElementById('led-grid');
    var pixels = [];
    var status = document.getElementById('led-preview-status');
    var fps = document.getElementById('led-preview-fps');
    var fpsStartTime = null;
    var fpsFrames = 0;
    var activeRequest = null;
    var timer = null;
    var lastCompleted = null;
    var intervalMs = 500;
    var intervalInput = document.getElementById('preview-interval');
    var intervalStatus = document.getElementById('preview-interval-status');
    var savingInterval = false;
    var intervalRevision = 0;
    var focused = document.hasFocus();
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
        return document.visibilityState === 'visible' && focused && document.hasFocus();
    }

    function schedule() {
        if (timer !== null) clearTimeout(timer);
        timer = null;
        if (!isForeground() || activeRequest) return;
        var delay = lastCompleted === null ? 0 : Math.max(0, lastCompleted + intervalMs - Date.now());
        timer = setTimeout(function () {
            timer = null;
            update();
        }, delay);
    }

    function applyInterval(value) {
        intervalMs = value;
        if (intervalInput && !savingInterval && document.activeElement !== intervalInput &&
            (intervalInput.disabled || (intervalInput.value && intervalInput.validity.valid))) {
            if (intervalInput.disabled) intervalStatus.textContent = '';
            intervalInput.value = value / 1000;
            intervalInput.disabled = false;
        }
    }

    function pause() {
        if (timer !== null) clearTimeout(timer);
        timer = null;
        resetFps();
        if (!activeRequest) return;
        activeRequest.abort();
    }

    function resetFps() {
        fpsStartTime = null;
        fpsFrames = 0;
        if (fps) fps.textContent = 'Preview: — FPS';
    }

    function update() {
        if (!isForeground() || activeRequest) return;
        var request = new XMLHttpRequest();
        var requestRevision = intervalRevision;
        activeRequest = request;
        request.open('GET', '/ledstate', true);
        request.responseType = 'arraybuffer';
        request.timeout = 3000;
        request.onload = function () {
            if (!isForeground()) return;
            var intervalHeader = request.getResponseHeader('X-Preview-Interval-Ms');
            var receivedInterval = Number(intervalHeader);
            if (!savingInterval && requestRevision === intervalRevision && intervalHeader &&
                Number.isInteger(receivedInterval) && receivedInterval >= 0 && receivedInterval <= 86400000) {
                applyInterval(receivedInterval);
            } else if (intervalInput && intervalInput.disabled && !savingInterval) {
                intervalStatus.textContent = 'Interval kon niet worden geladen.';
            }
            if (request.status !== 200 || !request.response || request.response.byteLength !== pixels.length * 3) {
                resetFps();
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
            if (fps) {
                var now = performance.now();
                if (fpsStartTime === null) {
                    fpsStartTime = now;
                } else {
                    fpsFrames++;
                    var elapsed = now - fpsStartTime;
                    if (elapsed >= 2000) {
                        fps.textContent = 'Preview: ' + Number((fpsFrames * 1000 / elapsed).toPrecision(2)) + ' FPS';
                        fpsStartTime = now;
                        fpsFrames = 0;
                    }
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
            resetFps();
            setStatus('Niet beschikbaar');
            if (intervalInput && intervalInput.disabled && !savingInterval) {
                intervalStatus.textContent = 'Interval kon niet worden geladen.';
            }
            var effect = document.getElementById('current-effect');
            if (effect) effect.textContent = 'Niet beschikbaar';
        };
        request.onloadend = function () {
            if (activeRequest === request) {
                activeRequest = null;
                lastCompleted = Date.now();
                schedule();
            }
        };
        request.send();
    }

    if (intervalInput) {
        intervalInput.addEventListener('change', function () {
            if (!intervalInput.validity.valid || !intervalInput.value) {
                intervalStatus.textContent = 'Vul een interval tussen 0 en 86400 seconden in.';
                return;
            }
            var value = Math.round(Number(intervalInput.value) * 1000);
            savingInterval = true;
            intervalInput.disabled = true;
            intervalStatus.textContent = 'Interval opslaan...';
            var request = new XMLHttpRequest();
            request.open('POST', '/setpreviewinterval', true);
            request.setRequestHeader('Content-Type', 'application/x-www-form-urlencoded');
            request.timeout = 3000;
            request.onload = function () {
                if (request.status !== 200) {
                    intervalStatus.textContent = 'Interval niet opgeslagen (' + request.status + ').';
                    return;
                }
                intervalRevision++;
                intervalMs = value;
                intervalStatus.textContent = 'Interval opgeslagen.';
                schedule();
            };
            request.onerror = request.ontimeout = function () {
                intervalStatus.textContent = 'Opslaan niet bevestigd; controleer de verbinding.';
            };
            request.onloadend = function () {
                savingInterval = false;
                intervalInput.disabled = false;
                intervalInput.value = intervalMs / 1000;
            };
            request.send('value=' + value);
        });
    }

    document.addEventListener('visibilitychange', function () {
        if (document.visibilityState === 'visible') schedule();
        else pause();
    });
    window.addEventListener('blur', function () {
        focused = false;
        pause();
    });
    window.addEventListener('focus', function () {
        focused = true;
        schedule();
    });

    update();
}

