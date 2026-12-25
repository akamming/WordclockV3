function updateColor(id, color) {
    var hex = [color.r, color.g, color.b].map(function (component) {
        return ('0' + component.toString(16)).slice(-2);
    }).join('');
    document.getElementById(id).value = '#' + hex;
    return hex;
}
